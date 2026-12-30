#include "stdafx.h"

#if defined(__ANDROID__)

#include "Core/Platform/Android/AndroidScreen.h"

#include <jni.h>

#include <SDL3/SDL_system.h>

#include "Core/Platform/Android/SurfaceResolution.h"

namespace
{
constexpr int kUnreadChoice = -1;

// Read from the phone once, then kept: the options window shows it every frame it is open.
int g_renderResolutionChoice = kUnreadChoice;

// The activity's class, org.mumain.client.MuMainActivity, whose static methods answer. Found from the activity
// object, not by name: a class lookup by name from native code can miss the app's own classes.
class ActivityClass
{
public:
    ActivityClass() : m_env(static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv()))
    {
        if (m_env == nullptr)
            return;
        m_activity = static_cast<jobject>(SDL_GetAndroidActivity());
        if (m_activity != nullptr)
            m_class = m_env->GetObjectClass(m_activity);
    }

    ~ActivityClass()
    {
        if (m_class != nullptr)
            m_env->DeleteLocalRef(m_class);
        if (m_activity != nullptr)
            m_env->DeleteLocalRef(m_activity);
    }

    ActivityClass(const ActivityClass&) = delete;
    ActivityClass& operator=(const ActivityClass&) = delete;

    JNIEnv* Env() const
    {
        return m_env;
    }
    jclass Class() const
    {
        return m_class;
    }

    jmethodID StaticMethod(const char* name, const char* signature) const
    {
        if (m_class == nullptr)
            return nullptr;
        const jmethodID method = m_env->GetStaticMethodID(m_class, name, signature);
        return ClearedException() ? nullptr : method;
    }

    // Whether the last call threw; the exception is cleared, the game goes on without the answer.
    bool ClearedException() const
    {
        if (!m_env->ExceptionCheck())
            return false;
        m_env->ExceptionClear();
        return true;
    }

private:
    JNIEnv* m_env = nullptr;
    jobject m_activity = nullptr;
    jclass m_class = nullptr;
};
} // namespace

int Core::Platform::Android::RenderResolutionChoice()
{
    if (g_renderResolutionChoice != kUnreadChoice)
        return g_renderResolutionChoice;
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("getRenderResolution", "()I");
    if (method == nullptr)
        return AutomaticResolution;
    const jint choice = activity.Env()->CallStaticIntMethod(activity.Class(), method);
    if (activity.ClearedException())
        return AutomaticResolution;
    g_renderResolutionChoice = choice;
    return g_renderResolutionChoice;
}

void Core::Platform::Android::SetRenderResolutionChoice(int choice)
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("setRenderResolution", "(I)V");
    if (method == nullptr)
        return;
    activity.Env()->CallStaticVoidMethod(activity.Class(), method, static_cast<jint>(choice));
    if (!activity.ClearedException())
        g_renderResolutionChoice = choice;
}

void Core::Platform::Android::HideSplash()
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("hideSplash", "()V");
    if (method == nullptr)
        return;
    activity.Env()->CallStaticVoidMethod(activity.Class(), method);
    activity.ClearedException();
}

std::string Core::Platform::Android::AppVersion()
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("getAppVersion", "()Ljava/lang/String;");
    if (method == nullptr)
        return {};
    const auto version = static_cast<jstring>(activity.Env()->CallStaticObjectMethod(activity.Class(), method));
    if (activity.ClearedException() || version == nullptr)
        return {};
    const char* text = activity.Env()->GetStringUTFChars(version, nullptr);
    std::string result = text != nullptr ? text : "";
    if (text != nullptr)
        activity.Env()->ReleaseStringUTFChars(version, text);
    activity.Env()->DeleteLocalRef(version);
    return result;
}

void Core::Platform::Android::TapFeedback()
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("tapFeedback", "()V");
    if (method == nullptr)
        return;
    activity.Env()->CallStaticVoidMethod(activity.Class(), method);
    activity.ClearedException();
}

void Core::Platform::Android::SendLog(const std::string& logFolder)
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("sendLog", "(Ljava/lang/String;)V");
    if (method == nullptr)
        return;
    const jstring folder = activity.Env()->NewStringUTF(logFolder.c_str());
    activity.Env()->CallStaticVoidMethod(activity.Class(), method, folder);
    activity.ClearedException();
    activity.Env()->DeleteLocalRef(folder);
}

float Core::Platform::Android::ScreenShortSideInches()
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("getScreenShortSideInches", "()F");
    if (method == nullptr)
        return 0.0f;
    const jfloat inches = activity.Env()->CallStaticFloatMethod(activity.Class(), method);
    return activity.ClearedException() ? 0.0f : inches;
}

// The Java side's surface size for a choice, from the shared rule (MuMainSurface.nativeSurfaceSize): {width, height}.
extern "C" JNIEXPORT jintArray JNICALL Java_org_mumain_client_MuMainSurface_nativeSurfaceSize(
    JNIEnv* env, jclass, jint screenWidth, jint screenHeight, jfloat pixelsPerInch, jlong memoryMegabytes, jint choice)
{
    const Core::Platform::Android::ScreenInfo screen{screenWidth, screenHeight, pixelsPerInch, memoryMegabytes};
    const Core::Platform::Android::SurfaceSize size = Core::Platform::Android::SurfaceSizeFor(screen, choice);
    const jint values[] = {size.width, size.height};
    jintArray result = env->NewIntArray(2);
    if (result != nullptr)
        env->SetIntArrayRegion(result, 0, 2, values);
    return result;
}

#endif
