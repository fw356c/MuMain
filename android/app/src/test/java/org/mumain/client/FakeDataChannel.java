package org.mumain.client;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.URLDecoder;
import java.nio.charset.StandardCharsets;
import java.security.KeyPair;
import java.security.Signature;
import java.util.Arrays;
import java.util.Base64;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * A data channel on localhost for the JVM tests: a minimal HTTP/1.0 server that answers GET with the files put into it
 * (404 for the others, or a set status; from the byte a Range asks for; cut short when told to), signs manifests like CI's manifest tool and counts the requests per path.
 */
final class FakeDataChannel implements AutoCloseable {
    private static final int SHUTDOWN_MILLISECONDS = 2000;

    private final ServerSocket mServer;
    private final Thread mThread;
    private final Map<String, byte[]> mFiles = new ConcurrentHashMap<>();
    private final Map<String, Integer> mStatuses = new ConcurrentHashMap<>();
    private final Map<String, Integer> mCuts = new ConcurrentHashMap<>();
    private final Map<String, Long> mSent = new ConcurrentHashMap<>();
    private final Map<String, AtomicInteger> mRequests = new ConcurrentHashMap<>();

    FakeDataChannel() throws IOException {
        mServer = new ServerSocket(0, 50, InetAddress.getLoopbackAddress());
        mThread = new Thread(this::serve, "FakeDataChannel");
        mThread.setDaemon(true);
        mThread.start();
    }

    /** The channel's address, as BuildConfig.DATA_UPDATE_URL is. */
    String url() {
        return "http://127.0.0.1:" + mServer.getLocalPort() + "/android-data/";
    }

    /** Serves the manifest, signed with `keys`. */
    void putManifest(String json, KeyPair keys) throws Exception {
        byte[] manifest = json.getBytes(StandardCharsets.UTF_8);
        put(DataUpdate.MANIFEST, manifest);
        put(DataUpdate.SIGNATURE, sign(keys, manifest));
    }

    /** Serves a data file under files/. */
    void putFile(String path, byte[] content) {
        put("files/" + path, content);
    }

    void put(String name, byte[] content) {
        mFiles.put("/android-data/" + name, content);
    }

    /** Answers `status` for a name (files/... for a data file) instead of its content. */
    void fail(String name, int status) {
        mStatuses.put("/android-data/" + name, status);
    }

    /** Each answer for `name` ends after `bytes` of what is left, as a dropped connection does. */
    void cutAfter(String name, int bytes) {
        mCuts.put("/android-data/" + name, bytes);
    }

    /** The bytes sent for a name over all requests. */
    long sent(String name) {
        return mSent.getOrDefault("/android-data/" + name, 0L);
    }

    int requests(String name) {
        AtomicInteger count = mRequests.get("/android-data/" + name);
        return count == null ? 0 : count.get();
    }

    int fileRequests() {
        int total = 0;
        for (Map.Entry<String, AtomicInteger> entry : mRequests.entrySet()) {
            if (entry.getKey().startsWith("/android-data/files/")) {
                total += entry.getValue().get();
            }
        }
        return total;
    }

    @Override
    public void close() throws Exception {
        mServer.close();
        mThread.join(SHUTDOWN_MILLISECONDS);
    }

    static byte[] sign(KeyPair keys, byte[] data) throws Exception {
        Signature signer = Signature.getInstance("SHA256withECDSA");
        signer.initSign(keys.getPrivate());
        signer.update(data);
        return (Base64.getEncoder().encodeToString(signer.sign()) + "\n").getBytes(StandardCharsets.US_ASCII);
    }

    private void serve() {
        while (!mServer.isClosed()) {
            try (Socket socket = mServer.accept()) {
                answer(socket);
            } catch (IOException e) {
                // Closed, or a client that went away.
            }
        }
    }

    private void answer(Socket socket) throws IOException {
        BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream(),
                StandardCharsets.US_ASCII));
        String requestLine = in.readLine();
        int from = 0;
        for (String header = in.readLine(); header != null && !header.isEmpty(); header = in.readLine()) {
            if (header.startsWith("Range: bytes=")) {
                from = Integer.parseInt(header.substring("Range: bytes=".length(), header.length() - 1));
            }
        }
        if (requestLine == null) {
            return;
        }
        String path = URLDecoder.decode(requestLine.split(" ")[1], "UTF-8");
        mRequests.computeIfAbsent(path, key -> new AtomicInteger()).incrementAndGet();
        Integer status = mStatuses.get(path);
        byte[] content = mFiles.get(path);
        if (status == null && content == null) {
            status = 404;
        }
        OutputStream out = socket.getOutputStream();
        byte[] body = status == null ? Arrays.copyOfRange(content, from, content.length) : new byte[0];
        String head = "HTTP/1.0 " + (status == null ? (from > 0 ? 206 : 200) : status) + " X\r\nContent-Length: " + body.length
                + "\r\nConnection: close\r\n\r\n";
        out.write(head.getBytes(StandardCharsets.US_ASCII));
        int length = Math.min(body.length, mCuts.getOrDefault(path, body.length));
        out.write(body, 0, length);
        out.flush();
        mSent.merge(path, (long) length, Long::sum);
    }
}
