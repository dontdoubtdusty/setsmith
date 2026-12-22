# Cards on Linux (Claude cloud sessions)

`setup.sh` prepares Setsmith in `/opt/setsmith`; `card.sh` makes a card with the same options as `tools/card.ps1`.
Cards go into `cards/` in this repo, which is public.

## Skip the wait
From nothing, setup takes about 2 minutes. A cloud environment can do it ahead and keep the result for about two days.
In the Claude Code web settings, edit the environment and set its setup script to:

    git clone --depth 1 https://github.com/dontdoubtdusty/setsmith /tmp/setsmith && bash /tmp/setsmith/tools/linux/setup.sh || true

Sessions still run `tools/linux/setup.sh` at the start: it finds the finished steps and redoes only what changed since.
It prints the seconds each step took. The network setting must allow GitHub and the Ubuntu package servers (the default does).
