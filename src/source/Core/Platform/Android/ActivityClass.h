#pragma once

#if defined(__ANDROID__)

#include <jni.h>

#include <SDL3/SDL_system.h>

namespace Core::Platform::Android
{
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
} // namespace Core::Platform::Android

#endif
