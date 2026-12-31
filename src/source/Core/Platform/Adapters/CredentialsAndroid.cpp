// Saved logins on a phone: AES-GCM with a key that never leaves the Android Keystore, on the Java side
// (org.mumain.client.LoginKeystore). A blob is the version byte, then what the Java side sealed.
#include "Core/Platform/PlatformCrypto.h"

#include "Core/Platform/Android/ActivityClass.h"

namespace
{
using Core::Platform::Android::ActivityClass;

// Calls a static byte[] method of the activity that takes a byte[]; false when it answers null or throws.
bool CallWithBytes(const char* name, const std::uint8_t* input, std::size_t inputSize,
                   std::vector<std::uint8_t>& output)
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod(name, "([B)[B");
    if (method == nullptr)
        return false;
    JNIEnv* env = activity.Env();
    const jbyteArray argument = env->NewByteArray(static_cast<jsize>(inputSize));
    if (activity.ClearedException() || argument == nullptr)
        return false;
    env->SetByteArrayRegion(argument, 0, static_cast<jsize>(inputSize), reinterpret_cast<const jbyte*>(input));
    const auto answer = static_cast<jbyteArray>(env->CallStaticObjectMethod(activity.Class(), method, argument));
    const bool threw = activity.ClearedException();
    env->DeleteLocalRef(argument);
    if (threw || answer == nullptr)
        return false;
    output.resize(static_cast<std::size_t>(env->GetArrayLength(answer)));
    env->GetByteArrayRegion(answer, 0, static_cast<jsize>(output.size()), reinterpret_cast<jbyte*>(output.data()));
    env->DeleteLocalRef(answer);
    return true;
}
} // namespace

bool mu_credentials_available()
{
    return true;
}

bool mu_encrypt_blob(const void* input, std::size_t inputSize, std::vector<std::uint8_t>& output)
{
    output.clear();
    if (input == nullptr || inputSize == 0 ||
        !CallWithBytes("sealLogin", static_cast<const std::uint8_t*>(input), inputSize, output))
        return false;
    output.insert(output.begin(), MU_CRYPTO_VERSION_AES256GCM);
    return true;
}

bool mu_decrypt_blob(const void* input, std::size_t inputSize, std::vector<std::uint8_t>& output)
{
    output.clear();
    const auto* data = static_cast<const std::uint8_t*>(input);
    if (data == nullptr || inputSize < 2 || data[0] != MU_CRYPTO_VERSION_AES256GCM)
        return false;
    return CallWithBytes("openLogin", data + 1, inputSize - 1, output);
}

// No build saved a phone's login before.
bool mu_decrypt_legacy_blob(const void*, std::size_t, std::vector<std::uint8_t>& output)
{
    output.clear();
    return false;
}
