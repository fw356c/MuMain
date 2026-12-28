# The sound pack

The game's sounds (`Data/Sound`) and music (`Data/Music`) are not in this repository nor in its builds. Whoever runs a
server publishes the ones they have to their own update server, and the PC launcher and the Android app download them.

| File | What it is |
|---|---|
| `used-files.txt` | The files the game's code and data name; only these are published. |
| `list_used.py` | Writes that list again after a sound was added or removed (`--check` only compares). |
| `publish-sounds.ps1` | Builds, signs and uploads the pack. |

Publish (Windows; needs Git for Windows for its openssl, the update key and the VM's SSH key), and again whenever the
sounds change; clients download only the files that differ:

```powershell
powershell -ExecutionPolicy Bypass -File publish-sounds.ps1 -SshKey C:\path\to\vm.key
```

`Get-Help .\publish-sounds.ps1 -Full` lists the other parameters (client folder, signing key, server); `-NoUpload` only
builds the pack. The names in the list that the client folder lacks are written to `missing.txt` in the work folder.

The update server gets `sounds/manifest.json` (the PC manifest's format), `manifest.json.sig` and `files/<path>`. A
client refuses a pack with a wrong signature or with anything outside the two folders. The new pack replaces the old
one only when it is whole.
