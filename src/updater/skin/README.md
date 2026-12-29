# The launcher's pictures

The art of the PC launcher is licensed to the server's owner, so it is neither in this repository nor in its builds and
releases, which are public. The owner publishes it to the update server; the launcher downloads it to `launcher-skin/`
in the client folder after the client's own update, and draws a plain header without it.

| File | What it is |
|---|---|
| `publish-launcher-skin.ps1` | Builds, signs and uploads the pack from a folder outside the repository. |

Publish (Windows; needs Git for Windows for its openssl, the update key and the VM's SSH key), and again whenever a
picture changes:

```powershell
powershell -ExecutionPolicy Bypass -File publish-launcher-skin.ps1 -SshKey C:\path\to\vm.key -SkinFolder C:\path\to\launcher-skin
```

The folder must hold `header.jpg` and may hold `logo.png` and `icon.ico` (see [the launcher's README](../launcher/README.md)). `-NoUpload` only builds the pack.

The update server gets `launcher-skin/manifest.json` (the PC manifest's format), `manifest.json.sig` and
`files/launcher-skin/<name>`; its nginx needs the `/launcher-skin/` location of the OpenMU repository's
`deploy/season2/update-server.conf`. The launcher refuses a pack with a wrong signature or with anything outside
`launcher-skin/`.
