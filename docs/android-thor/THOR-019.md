# Android 0.1.9

These are intentional Android changes [CHOSEN, not recovered]. They adapt the
[navigation, frame pacing and tactical map work](https://github.com/sami16kazah/open-bf2-android/blob/3a511adef3a0c11e5f3fc9bc5001d7f216fe828d/docs/gles-backend.md)
by sami16kazah to the Thor client. Related reports cover
[large maps](https://github.com/sami16kazah/open-bf2-android/issues/5),
[controller support](https://github.com/sami16kazah/open-bf2-android/issues/1) and
[performance](https://github.com/sami16kazah/open-bf2-android/issues/12).
The installed layouts, local career, desktop builds, engine ABI, network
events and content formats stay unchanged.

* Deployment sets the local server's bot difficulty from 10 to 100 percent,
  initially 50. The native server receives a validated integer. AI scripts
  which override the server settings can still control difficulty.
* Setup sets the frame limit for new sessions, initially 60 FPS. The
  preferred display mode must have the same dimensions and an integer
  multiple of the requested frame rate. If none fits, Android chooses the
  refresh rate. The engine sleeps until the last millisecond of the wait.
* On a large camera jump, the renderer builds visible grass nearest first
  with a 3 ms target between patches. A single patch can take longer.
* The AI library checks portal indices, handles a missing vehicle routing
  entry with the first available cost table, and unregisters the actual
  primitive creator on map teardown. A ground route table cannot create
  missing water navigation. No map data is generated or replaced.
* The export includes the previous engine log and ten-second frame samples.
  Setup shows the most recent game process failure where Android 11 or
  later reports a crash, low memory or an unresponsive application.

## Device checks

Deploy on Gulf of Oman with a bot-enabled 64 layout. Compare 30 and 60 FPS
at the same resolution, using separate launches and identical rosters.
Compare the exported frame samples, inspect boats, and try a respawn across
the map. Form a squad and check LT orders, RB zoom, left-stick pan and RT
selection. Verify that closing the map releases inputs. Place a mine and
repeat after a map change. Check that earned BFHQ items survive an update.
These checks require game data and hardware.
