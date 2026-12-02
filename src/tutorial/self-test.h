// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: automatic lesson playthrough.
 *
 * Start the app with TMR_SELFTEST=<report file> (tutorial/selftest.sh does this). It plays every
 * lesson with the "- Solve:" lines written in the lesson files, through the real app: real
 * documents, real tool and dialog locks, real path commands, and the real Tutorial panel
 * auto-advance. Each step is recorded PASS, FAIL or SKIP (with a reason) in the report, then the
 * app quits. Nothing here runs unless the environment variable is set.
 */
#ifndef SEEN_TUTORIAL_SELF_TEST_H
#define SEEN_TUTORIAL_SELF_TEST_H

namespace Inkscape::Tutorial::SelfTest {

/// Called when a Tutorial panel is created. Starts the playthrough once, if TMR_SELFTEST is set.
void maybe_start();

/// True while the playthrough runs (the start menu and other prompts stay out of the way).
bool active();

} // namespace Inkscape::Tutorial::SelfTest

#endif // SEEN_TUTORIAL_SELF_TEST_H
