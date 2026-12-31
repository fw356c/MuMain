#include "stdafx.h"

#if defined(__ANDROID__)

#include "Core/Platform/Android/AndroidScreen.h"

#include <jni.h>

#include "Core/Platform/Android/ActivityClass.h"
#include "Core/Platform/Android/SurfaceResolution.h"

namespace
{
using Core::Platform::Android::ActivityClass;

constexpr int kUnreadChoice = -1;

// Read from the phone once, then kept: the options window shows it every frame it is open.
int g_renderResolutionChoice = kUnreadChoice;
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

void Core::Platform::Android::RetypeKeyboard(int inputType, int x, int y, int width, int height)
{
    const ActivityClass activity;
    const jmethodID method = activity.StaticMethod("retypeKeyboard", "(IIIII)V");
    if (method == nullptr)
        return;
    activity.Env()->CallStaticVoidMethod(activity.Class(), method, static_cast<jint>(inputType), static_cast<jint>(x),
                                         static_cast<jint>(y), static_cast<jint>(width), static_cast<jint>(height));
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
