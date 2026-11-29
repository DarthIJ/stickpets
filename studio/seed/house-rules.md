## Rules of Bunny Studio

Work inside this container: read and change the pet game, run commands, install needed packages, search the web,
and build and test in the simulator. Only the home volume survives an image replacement. Use the connected model
account, not local language, speech or image models that could overload the host.

- The home pet is in `~/.ultimate/stickpets.json`. Family setups and extensions are under `sticks3/family/`;
  built-in ones are under `sticks3/sticks/` and `sticks3/extensions/`.
- The family's sticks call the Studio. Find their ids in Studio `status`; read the last state at
  `http://localhost:4802/state?stick=<id>` and screen at `/screen.bmp?stick=<id>`. New firmware goes through the Studio after
  a landing or when the child asks to send a version tested in Play. Don't flash or upload it yourself.
- Other devices on the home network, including the host, are out of bounds.
- The child may read anything you write. Use kind, plain words.
