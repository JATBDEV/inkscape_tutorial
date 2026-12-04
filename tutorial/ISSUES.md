# Tutorial Mode: issues from James's testing (2026-12-02)

Fixed 2026-12-02 (James said go at 09:50). Not yet re-tested on screen.

| # | Issue | Where seen | Likely cause (from reading the code, not yet confirmed) |
|---|---|---|---|
| 1 | Empty peach (amber) box between Show me/Hint and "What you just learned" on a finished lesson | L1-01 complete | The hint card (and the other hidden parts of the step view) are shown again by a `show_all()` from the dock after the panel hides them. The panel never sets `set_no_show_all`, so hidden widgets pop back up empty. |
| 2 | Stray blue dot under the intro text | L1-01 complete | Same cause as #1: it is the blue step-number badge with no number in it. The intro text, Show me and Hint should also be hidden on a finished lesson. |
| 3 | Show me button does nothing | L1-01 | Only L1-03 has a demo written (`- Demo:` line). On steps with no demo the button should be hidden, but #1's `show_all()` brings it back, and pressing it has nothing to run. The design also expects Show me on every step, so most steps need demos written (or a generic one, e.g. highlighting the menu or tool). |
| 4 | Can't draw anything on the canvas, even with Tutorial mode off. Can't pan or move the canvas either: the whole canvas is unresponsive (James, 09:42). **Blocker.** | after L1-01 | Probably a real bug, not the locks: tutorial mode was off in the screenshot, and then nothing is locked. The tutorial overlay sits on top of the canvas (for toasts, callouts and demos). Its full-size drawing layer (`_draw`, a Gtk::DrawingArea) has its own input window, and the overlay's pass-through setting doesn't reach it, so it likely swallows every click. To confirm on screen. Separately, when tools *are* locked, the only feedback is a status-bar flash, which is easy to miss. |
| 5 | The yellow "?" in the top TMR bar does nothing when clicked | title strip | It isn't a button. It's the learner-avatar placeholder: it shows the learner's initials and falls back to "?" when no name is set (`title-strip.cpp`, pref `/tutorial/learner_name`). It reads as a help button. Options: show a person icon instead, or make it a real button (help, or set your name). |
| 6 | Steps 2 and 3 of L1-01 never tick off, however many times Document Properties is changed | L1-01 | From the screenshot: step 1 *did* pass ("Step 1 done. Nice one!"), and the panel is waiting for the black "Next: Set the display units..." button to be pressed. That follows the design note ("Next stays muted until done", learner moves on). While it waits it stops checking, so the later changes aren't seen until Next is pressed. Easy to miss. Fix idea: move on by itself about 1.5 s after a step passes (Back stays available), and tick any later steps that are already true. **James (09:45): the big bottom button reads as "next page", not "next step". Agreed fix: steps advance on their own; the big button is only for moving to the next lesson.** |
| 7 | Header reads "Step 1 of 3About 5 min left" (no gap) | panel header | The step count and time are packed at the two ends of one row, but the row isn't stretched to the panel width, so they run together. |
| 8 | Finishing L1-01 pops up "New dialog unlocked: Document Properties, Try it now", for the dialog the learner has just been using | L1-01 complete | By design a lesson lends you its tools while you're on it and keeps them unlocked when you finish, so the "unlocked" moment fires at the end, after you've already used it. Fix idea: celebrate the unlock when the lesson *starts* ("This lesson unlocks Document Properties"), and at the end only say it's yours to keep (in the recap, no popup). Same for every lesson (L1-02 Rectangle/Ellipse, etc.). |
| 9 | Unlock popup can't be dismissed: "Later" does nothing, and "Try it now" does nothing either (James, 09:46) | after L1-01 | Very likely the same cause as #4: the full-size drawing layer sits above the popup's buttons and takes the clicks. |
| 10 | With the unlock popup showing, the whole app locks: can't select anything, and Back/Next in the Tutorial panel don't respond | after L1-01 | The panel isn't under the canvas overlay, so #4's cause alone doesn't explain this. Either something grabs all input app-wide (the demo runner's "pause learner input" mode stuck on, or a GTK grab from the popup), or the app has frozen (a busy loop in the 0.4 s lesson-check timer). Next time: does the menu bar still respond, and does Windows say "Not responding"? |
| 11 | Next lesson opens in a new Inkscape window | lessons with a starter file (L1-03, 04, 06, 07, 08, 09) | Deliberate for now: the starter drawing replaces the open one only if it has no unsaved changes, otherwise it opens a new window so nothing is lost. After L1-01/02 the practice page is always unsaved, so it always opens a new window. Proposed: replace practice drawings in the same window, and only ask if the learner saved the drawing to their own file. Waiting for James. |

## Round 2 (2026-12-02, 10:06 onwards)

| # | Issue | Fix |
|---|---|---|
| 12 | "This lesson unlocks" pop-up stays up; its buttons can't be clicked | Moved out of the click-through canvas layer into its own small overlay; hides itself after 10 s |
| 13 | Fill and Stroke changes not picked up (L1-03/L1-04 width steps) | Width check failed at exactly 0.1 mm (float rounding); checks now allow 0.0001 slack |
| 14 | Step card and step list contradict each other | Overview at the top; steps as one list with the current step opened up in place; every step's first line is now its outcome |
| 15 | Instructions too vague ("nowhere near enough info") | Every L1 step rewritten as outcome + numbered clicks, exact colour codes, which object to click |
| 16 | Palette blue didn't match the Score colour | New "TMR Laser" colour strip with only Cut / Score / Engrave; lessons teach click = fill, Shift+click = outline |
| 17 | Layers and Objects won't open in L1-04 | It only unlocked in L1-09; L1-04 now unlocks it too |
| 18 | "Step 1 of 3About" and the top bar bunched up | UI::pack_end only right-aligns into spare space; fixed in 6 places |
| 19 | Fill and Stroke covers the Tutorial tab | Dialogs now open in their own notebook below the Tutorial panel |

## Round 3 (2026-12-04)

| # | Issue | Fix |
|---|---|---|
| 20 | L1-04 step 1 asks for the "fold" line, star and circle, but the canvas is a blank "New document 1" | Starting Tutorial Mode while it was already running opened a blank window in the running app, and only the first window of a run brought the lesson drawing back. Now a second launch raises the window with the lesson drawing; any new blank window gets the drawing if it isn't open anywhere; and the panel shows "This window doesn't have the lesson drawing. Open it" otherwise |
| 21 | Closing one of two Inkscape windows quits the whole app (found while testing #20, already in the 2026-12-03 build) | Not fixed yet |
