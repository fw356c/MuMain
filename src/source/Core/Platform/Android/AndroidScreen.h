#pragma once

#if defined(__ANDROID__)

#include <string>

// The phone's screen, as the Java side (org.mumain.client.MuMainActivity) knows it: the image quality the game's
// surface is drawn at, and the screen's physical size. Called from the game's thread.
namespace Core::Platform::Android
{
// The player's image quality choice (SurfaceResolution.h), as saved on the phone.
int RenderResolutionChoice();

// Saves the choice and resizes the surface to it, without a restart: the window follows the new size before a
// later frame (Winmain.cpp's FollowWindowPixelSize).
void SetRenderResolutionChoice(int choice);

// The screen's short side in inches, 0 when the phone doesn't tell.
float ScreenShortSideInches();

// The app's version, such as "0.1.70"; empty when the phone doesn't tell.
std::string AppVersion();

// The phone's own tick for a touch, unless its settings turn it off.
void TapFeedback();

// The game drew its first frame: the opening picture over the surface fades out. Once is enough.
void HideSplash();

// Gives the open keyboard another type, a value of android.text.InputType, and the area of the field it now types in.
// SDL sets the type only as the keyboard opens.
void RetypeKeyboard(int inputType, int x, int y, int width, int height);

// Opens Android's share list with the game's log, from the folder it is in (UTF-8).
void SendLog(const std::string& logFolder);
} // namespace Core::Platform::Android

#endif
