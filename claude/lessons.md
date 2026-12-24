# Lessons

One line each: what happened, then the rule.

- 2026-12-23: After leaving full screen the window showed old pixels. A forced size event and refresh did not help, because Windows thought the window was hidden: it went full screen before it was first shown, and wx put that saved "hidden" style back. Rule: when nothing repaints, check `IsWindowVisible` first, and switch full screen only through `theme::show_fullscreen`.
- 2026-12-23: The redesign's bigger card doubled the time per typed letter (65 to 140 ms), which no screenshot shows. Rule: after changing the editor's size or drawing, time typing against the old build, and look at a screenshot to be sure the letters really arrived.
- 2026-12-23: Editing upstream files with a script changed their line endings, so whole files showed as changed. Rule: before committing, compare `git diff --stat` with `git diff --ignore-space-at-eol --stat`; upstream files keep CRLF in the repo.
- 2026-12-24: A four-chapter Saga was drawn without chapter IV, and then still said "Sacrifice after III"; the checker and Setsmith printed nothing. Rule: "nothing unusual" is not proof, so compare every line of the card file with the PNG, reminder text included.
