# Repository Agent Rules

- **Git Operations:** Never use `git add`, `git commit`, or `git push` to make changes to the repository. You are allowed to use `gh` and `git` to check diffs, repository status, pull requests, and more, but never to change the codebase. Modifying the repository's git state is entirely reserved for the user.
- **PlatformIO CLI:** You can use the PlatformIO CLI (`pio`) to build and manage projects.
  - To build a project, navigate to the project directory (e.g., `cd tft-basic-demo`) and use the command `pio run`.
  - To build and upload to a device, the command is `pio run --target upload`.
- **Uploading Code:** NEVER upload code to any device. Even though you know the `pio run --target upload` command, you must always ask the user to manually upload the code.
