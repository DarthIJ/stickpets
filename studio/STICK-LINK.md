# The stick link

The stick always calls the Studio; the Studio never has to reach it directly. The stick says `hello` with what it runs and a screenshot, and pulls a new version when the Studio
offers one. Each update is checked against its SHA-256 before it is installed, and runs on trial with the rollback the
firmware already has (`sticks3/core/net.h`).

## Finding the Studio

With no saved address, or after three failed hellos, the stick looks for `_stickpets._tcp` over mDNS and tries
`http://<ip>:<port>` from the first answer. It keeps any saved address as a fallback. `studio/stickpets.service` is an
Avahi advertisement for the **host**, not the container: Docker's bridge doesn't send LAN multicast. On an Avahi host, install it at
`/etc/avahi/services/stickpets.service`, changing the advertised port if Studio publishes the door on another port.

A `STICK_PAIRING=1` build saves `STUDIO_URL` (and `STICK_PAIRING=token` also `STICK_TOKEN`) in NVS (`studio`, keys `url` and `token`);
normal updates leave them alone. The `pair` action is only for legacy My stick (`mine`, the home pet from `~/.ultimate/stickpets.json`):
it still makes `~/.studio/secrets/STICK_TOKEN` and returns the first `STUDIO_ORIGINS` address with its port + 2.
The simulator skips mDNS: give it `SIM_STUDIO_URL`, `SIM_STICK_MAC` (default `020000000001`), and for legacy tests
`SIM_STICK_TOKEN`.

## Trust on the home network

The door is open by the user's choice: anyone on the home network can see and update sticks; keep it off untrusted
networks. MAC and pet headers identify a stick, not a person. SHA-256 and length checks catch damaged transfers;
they do not authenticate a Studio.

## The door: port 4802

A small HTTP server in the Studio (container port 4802, published like 4800 and 4801). Sticks send `X-Stick` (their
Wi-Fi MAC, 12 lower-case hex digits without colons) and `X-Stick-Pet` (`PET_NAME`) on every request. A valid legacy
`Authorization: Bearer <token>` always selects `mine` and defaults an absent pet to the home pet; the Studio records its
MAC when it gets one. Otherwise both headers are required (`400` if missing or invalid), even with a wrong token.
The first hello registers the MAC and its pet in `~/bunny/sticks.json` if the pet has a matching setup file in the family’s
game (`403` otherwise). Later hellos keep the pet's name, firmware and last-seen time there. Each new stick's builds
and journal are under `~/bunny/sticks/<mac>/`; My stick's paths stay as before.

| Request | Body | Answer |
|---|---|---|
| `POST /hello` | `text/plain`: unchanged `/state` text, ending in `firmware <commit> trusted <0\|1> wifi <saved\|none> image <hex16\|-\|?> rejected <hex16\|-\|?>`, newer firmware adding why after a rejected image (`aborted power-on`, sticks3/README.md) | `200 text/plain`: `ok\n`, or `update <sha256> <bytes> <commit>\n`; once registered, a different `X-Stick-Pet` ends the offer and shows `wrong-pet` |
| `PUT /screen` | `image/bmp`, at most 256 KB: the same picture as the stick's `/screen.bmp` | `204` |
| `GET /firmware/<sha256>` | — | `200 application/octet-stream` with `Content-Length`: the image on offer now with that SHA-256; `404` for any other, and once that offer is settled or superseded |
| `POST /got/<sha256>` | — | `204`: the stick has every byte of that offer and its SHA-256 matched, and is about to install it; counted once per offer. `404` when it is not the offer on now |
| `GET /screen.bmp` | — | the last screen the stick sent (`404` before any), for Play's My stick. No token; defaults to `mine`, with `?stick=<mac>` for another |
| `GET /state` | — | the last hello's text, with a first line `seen <seconds ago>` (`404` before any), for the Studio's agents. No token; defaults to `mine`, with `?stick=<mac>` for another |

`<sha256>` is the whole image's SHA-256 in 64 lower-case hex digits. `image` and `rejected` on the state line name
images as before: the first 8 bytes, in hex, of the SHA-256 ESP-IDF appends to each image (its last 32 bytes).

## The stick

- Says `hello` once it is online, then every 60 s, and at once when a version on trial becomes trusted. After a
  `200` hello it sends its screen.
- On `update`, and only while it is trusted and no other update (such as ArduinoOTA from a developer's computer) holds the updater:
  downloads the image, checks its length and SHA-256 over every byte as it writes it (`Update`), and only when both
  match says `got`, finishes the update, saves the game and restarts onto it (on trial). `got` failing doesn't stop
  the install: the next hello settles it anyway.
  Anything else (a short read, a wrong hash, a timeout) aborts the update: nothing changes, and the next hello tries
  again.
- The game never stalls for the link: on the stick it runs in its own task. Requests time out (hello and screen 5 s;
  the download 30 s without a byte).
- Shows its updating screen with progress while the download runs.

## The Studio

- A `hello` marks the stick awake (until 90 s without one) and settles the last update as before: kept (`image` is the
  one sent and `trusted 1`), turned down (`rejected` is the one sent: never offered again), or still on trial.
- It builds one image at a time, in each stick’s own workspace. It looks for a setup naming that pet in
  `sticks3/family/sticks/` before `sticks3/sticks/` at the commit it builds. Inside each folder it prefers
  `<pet>.json`, then the first matching name in order. A family file shadows the public file of the same name.
  No matching setup shows `cant-build`. It offers the game’s main (or a version sent by hand) only to a stick with the matching pet, and only when it’s trusted, runs
  something else, the image passed its checks, it was not turned down, and nothing sent in
  the last 3 minutes is still unsettled; three offers the stick downloaded without keeping or turning down mark it
  not taken.
- An offer counts as sent (a try, and the start of the 3-minute settle) only when the stick says `got` for it, never
  when the Studio has merely written the bytes out. The offer then ends: its URL answers `404`, and the next hello
  settles it (on trial, kept or turned down) before anything is offered again.
- Every answer carries `Content-Length` (no chunked answers).
