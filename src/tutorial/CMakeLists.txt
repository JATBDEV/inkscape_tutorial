# SPDX-License-Identifier: GPL-2.0-or-later
# TMR tutorial mode (fork-only code)

set(tutorial_SRC
  curriculum.cpp
  preflight.cpp
  tutorial-manager.cpp
  self-test.cpp

  # -------
  # Headers
  curriculum.h
  preflight.h
  tutorial-manager.h
  self-test.h
)

# Tool bar lock states, canvas toast / unlock callout / demo runs, title strip
list(APPEND tutorial_SRC
  canvas-layer.cpp
  demo-runner.cpp
  title-strip.cpp
  tmr-ui.cpp
  tool-decorator.cpp

  canvas-layer.h
  demo-runner.h
  title-strip.h
  tmr-ui.h
  tool-decorator.h
)

add_inkscape_source("${tutorial_SRC}")
