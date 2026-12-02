# Set up StickPets

Every step to go from a new StickS3 to a child playing with their pet and changing it in the Studio. An agent (Claude
Code, Pi) can follow this file for you: the README has the prompt. Commands run from this repository's folder.

## 1. Choose the pet

Ask your child which pet they want: `starter`, `dragon`, `dinosaur`, `alien`, `robot`, `wizard`, `football`,
`popstar` or `chicken`. Each has a setup file in `sticks3/sticks/<pet>.json`, in English. Call it `PET` below (for
example `dragon`).

For a stick in Spanish or Italian, give it your family's own setup file, which wins over the shared one, and commit
it (the Studio starts from this checkout's last commit). Replace `dragon` with your pet's name:

```powershell
New-Item -ItemType Directory -Force sticks3/family/sticks
Copy-Item sticks3/sticks/dragon.json sticks3/family/sticks/dragon.json
# then open the copy and set "language" to "es" or "it"
git add sticks3/family/sticks/dragon.json
git commit -m "Our dragon stick"
```

## 2. Install what the computer needs

- [Docker Desktop](https://www.docker.com/products/docker-desktop/) for Windows. Check in PowerShell:
  `docker compose version`.
- [Git for Windows](https://gitforwindows.org/) and [Node.js 20](https://nodejs.org/) or newer.
- [WSL 2](https://learn.microsoft.com/en-us/windows/wsl/install) with Ubuntu (`wsl --install` in an admin
  PowerShell, then reboot). Open Docker Desktop → Settings → Resources → WSL Integration and turn on Ubuntu.
- [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) for the stick's first
  install over USB — install it **inside WSL** using `pipx`, which keeps it isolated from everything else
  (open the Ubuntu app and run):
  ```sh
  sudo apt install -y pipx
  pipx install platformio
  pipx ensurepath   # adds ~/.local/bin to PATH; restart the Ubuntu app after this
  ```
  Check: `pio --version`.
- [usbipd-win](https://github.com/dorssel/usbipd-win/releases) so WSL can see the stick's USB port. Install the
  `.msi` from its releases page.

**All commands in steps 3–5 run inside WSL (the Ubuntu app), not in PowerShell**, except where noted.

## 3. Start the Studio

Open the Ubuntu app. Find your computer's Wi-Fi address:

```powershell
# Run this in PowerShell, not WSL — note the IPv4 address next to "Wi-Fi"
ipconfig
```

That address is `IP` below. Now switch to WSL and write `studio/.env` with the real address and pet:

```sh
cat > studio/.env << 'EOF'
STUDIO_ORIGINS='http://192.0.2.10:4800 http://localhost:4800'
STUDIO_PET=dragon
STUDIO_LANGUAGE=en          # or es, it: the Studio's words and the helpers' language
EOF
```

Replace `192.0.2.10` with your IP and `dragon` with your pet. Build and start the Studio (the first build
downloads Ultimate and the stick's toolchain, so it takes a while):

```sh
STUDIO_HOST=local studio/deploy
```

Let the family's copy follow this repository, so **Grown-ups → Update** offers new StickPets versions:

```sh
docker exec bunny-studio git -C esp32 remote add upstream https://github.com/jfanals/stickpets.git
```

Open `http://localhost:4800` in a browser on this computer. Hold **Grown-ups** for three seconds and **connect a
model account** (a Claude or ChatGPT subscription, or an API key). Do it on this computer, not over the Wi-Fi, so
the key never crosses the network. Then say hi to Bun-Bun: it should answer.

The Studio restarts with Docker. To run it on a home server instead, use `STUDIO_HOST=user@server studio/deploy`
from your computer, with the server's address in `STUDIO_ORIGINS`.

## 4. Put the pet on the stick

Plug the stick into this computer with USB-C.

**Attach the USB port to WSL** (run this in PowerShell as administrator each time you plug in):

```powershell
# List USB devices and find the one for the stick (usually "USB Serial" or "CP210x")
usbipd list
# Attach it — replace 1-1 with the BUSID shown next to your device
usbipd attach --wsl --busid 1-1
```

Switch to WSL. Flashing replaces the stick's original firmware: to keep a copy, back it up first, **outside this
folder**:

```sh
pipx run esptool --chip esp32s3 read_flash 0 0x800000 ~/sticks3-original.bin
```

Then flash the pet. Replace `Our Wi-Fi`, the password, `192.0.2.10`, and `dragon` with yours:

```sh
cd sticks3
WIFI_SSID='Our Wi-Fi' \
  WIFI_PASSWORD='password' \
  OTA_PASSWORD="$(openssl rand -base64 12)" \
  STICK_PAIRING=1 \
  STUDIO_URL="http://192.0.2.10:4802" \
  STICK=dragon \
  pio run -e sticks3 -t upload
```

If the upload can't find the stick, run `pio device list` to check the port and pass `--upload-port /dev/ttyUSB0`
(or whatever it shows).

The stick saves the Wi-Fi name and password in its own storage. They never go into git or the Studio, but this
build leaves them in `sticks3/.pio/`: delete that folder afterwards if you like.

The stick restarts with an egg. Within a minute it says hello to the Studio, and Play's 📟 stick view shows its
screen. From now on every change your child says yes to reaches the stick by itself, the next time it is awake.

## 5. Hand it over

Open `http://IP:4800` on your child's tablet or computer and add it to the home screen. Show them:

- **Shake the egg** on the stick to hatch it.
- In the Studio, tell Bun-Bun what to make. A builder works on it; **Try my changes** plays it in Play; saying yes
  sends it to the stick.

## Later

- **New StickPets versions:** Grown-ups → **Update**. Your family's own pets and games in `sticks3/family/` stay.
- **A new Studio image** (Ultimate or the Studio changed): `git pull`, then `STUDIO_HOST=local studio/deploy` in
  WSL. The family's game, chats and settings live in the `bunny-studio_home` Docker volume and stay.
- **Another stick:** step 4 with its own setup (a copy of a setup file in `sticks3/family/sticks/`).
- **Something wrong?** `docker logs bunny-studio` in WSL, and [studio/README.md](studio/README.md).
