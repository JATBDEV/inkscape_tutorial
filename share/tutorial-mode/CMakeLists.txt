# SPDX-License-Identifier: GPL-2.0-or-later
# TMR tutorial mode lesson data. lessons.xml is generated from tutorial/lessons
# by tutorial/lessons2xml.py; re-run it after editing a lesson.

install(FILES lessons.xml DESTINATION ${INKSCAPE_SHARE_INSTALL}/tutorial-mode COMPONENT inkscape)
install(DIRECTORY media DESTINATION ${INKSCAPE_SHARE_INSTALL}/tutorial-mode COMPONENT inkscape)
