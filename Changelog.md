[ - Changelog - ] Date/Hour format: DD/MM/YYYY 24H (GMT -3)
*C++ code 100% made by Claude Sonnet 4.5, 4.6 & 5.5
GPT-5.2, Gemini 3 (Until 1.16.1) and Z.AI GLM-5-Turbo (V2.00+).*

Current version: TinyCEF V2.03.0 [CEF 158.0.7]

TinyCEF V2.03.0 [CEF 158.0.7] - 07/12/2026 00:23
-Updated CEF to 158.0.7 (Chromium 158.0.8127.108)

TinyCEF V2.02.1 [CEF 145.0.27] - 06/12/2026 23:35
- Paths have been adapted to work with the new 

TinyCEF V2.02.0 [CEF 145.0.27] - 19/04/2026 17:22
- Every single failed trial to parse uBlock settings page
was removed. uBlock-wise, TinyCEF is in the same state
now as it was in V1.16.1. No new attempt will be done in
the near future.
- Some typos corrected in all files.

TinyCEF V2.01.6 [CEF 145.0.27] - 16/04/2026 05:31
- Context corrections

TinyCEF V2.01.5 [CEF 145.0.27] - 12/04/2026 03:29
- Test version

TinyCEF V2.01.4 [CEF 145.0.27] - 12/04/2026 09:52
- Implemented CefRequestHandler, to unblock uBlock page

TinyCEF V2.01.4 [CEF 145.0.27] - 12/04/2026 02:15
- New uBlock URL get and open method, i think we're getting there

TinyCEF V2.00.0 [CEF 145.0.27] - 11/04/2026 09:34
- HUGE refactor needed, because the older TinyCEF structure
limited the Browser creation, making multi-tab impossible;
- New attempt at making uBlock page work.

TinyCEF V1.16.1 [CEF 145.0.27] - 17/03/2026 14:11
- TinyCEF-SP process now opens in Above Normal priority;
- New framerate optimizations.

TinyCEF V1.16.0 [CEF 145.0.27] - 01/03/2026 09:33
- Now, the CEF itself creates the "CEF" file. This prevents
GameMaker from crashing if you restart the game;
- New flags trying to make UBO dashboard page work;
- Frame Scheduling removed;
- Framerate caps removed, now it's up to 1000!
- Updated CEF version (Chromium 145.0.7632.117).

TinyCEF V1.15.3 [CEF 143.0.13] - 19/01/2026 22:13
- Fixed uBlock Origin Lite not loading in compiled project

TinyCEF V1.15.2 [CEF 143.0.13] - 07/01/2026 17:51
- Slight changes on tinycef_app.cpp 
  (trying to access extensions page)

TinyCEF V1.15.1 [CEF 143.0.13] - 06/01/2026 09:46
- Added uBlock Origin Lite integration!

TinyCEF V1.15.0 [CEF 143.0.13] - 06/01/2026 07:17
- First Stable release!
- Caret now REALLY works!
- Changed TinyCEF cache folder location to prevent writing
  to unauthorized system directory.

TinyCEF V1.14.3 [CEF 143.0.13] - 26/12/2025 20:32
- The favicon is no longer passed to the sprite. 
  Now, it's passed via buffer, directly to the Surface. 
  This makes favicon updates faster, reduces code breakage, 
  and results in cleaner code.

TinyCEF V1.14.2 [CEF 143.0.13] - 26/12/2025 00:31
- Same as previous, but with a MASSIVE code rebuild!
  TinyCEF for the first time can render 4K videos without 
  a single stutter!

TinyCEF V1.14.1 [CEF 143.0.13] - 25/12/2025 23:34
- LoopWork became internal, virtually eliminating stuttering. 

TinyCEF V1.14.0 [CEF 143.0.13] - 25/12/2025 21:17
- Updated CEF version (Chromium 143.0.7499.170);
- Added go back and go forward functions.

TinyCEF V1.13.0 [CEF 142.0.14] - 25/12/2025 09:25
- 4 severe memory leaks fixed!

TinyCEF V1.12.1 [CEF 142.0.14] - 06/12/2025 23:06
- Removed "tinycef_reinit_with_locale" function, as it was
dangerous, because it could break the CEF RT.

TinyCEF V1.12.0 [CEF 142.0.14] - 04/12/2025 21:24
- Dynamic locale change added

TinyCEF V1.11.0 [CEF 142.0.14] - 04/12/2025 15:03
- Favicon and URL auto-update systems added;

TinyCEF V1.10.0 [CEF 142.0.14] - 02/12/2025
- Tabs system added;
