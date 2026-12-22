## ADDED Requirements

### Requirement: Self-service sign-up
The sign-up page SHALL create a normal player account from a name and a password typed twice, without GM rights, and SHALL
refuse invalid names or passwords, mismatched passwords, reserved names, a wrong invite code (when one is set), names that
already exist, attempts above the rate limit and accounts above the cap. It SHALL never change an existing account.

#### Scenario: A mate signs up and logs in
- WHEN a mate submits name "Mate1" and the same valid password twice
- THEN account MATE1 exists, and the game client logs in with that name and password

#### Scenario: Taken name
- WHEN someone submits the name of an existing account
- THEN the page says the name is taken and the existing account's password is unchanged

### Requirement: Backups before changes
Before the build-and-test script stops the servers, it SHALL back up the auth and characters databases, and it SHALL refuse
to stop them while a real player is online unless forced.

#### Scenario: The owner is playing
- WHEN rebuild-and-test runs while the owner's character is online
- THEN it stops with "players online" and nothing is restarted

### Requirement: Client updates for friends
The sign-up web server SHALL offer the client files the owner last published (client patch, Arpg* addons, unlocked exe, the
updater itself) and the small client kit. The updater SHALL download only files that differ, SHALL check size and SHA-256 of
every download before it installs any of them, and SHALL write and delete only the client patch, the unlocked exe, its own
folder, files in Arpg* addon folders, and the folders of optional addon packs the mate ticked (never Blizzard_* folders). Files reach mates only when the owner publishes.

#### Scenario: First install
- WHEN a mate runs the kit's installer on a 5.4.8 client
- THEN the client has the patch, every Arpg* addon and the exe, its realmlist is the owner's address, and its other files are unchanged

#### Scenario: One addon file changed
- WHEN the owner publishes a changed addon file and a mate starts the game with the shortcut
- THEN only that file is downloaded, files we removed from the addon are deleted, and the game starts

#### Scenario: Damaged download
- WHEN a downloaded file does not match the published checksum
- THEN nothing is installed and the mate sees an error

#### Scenario: Path outside our files
- WHEN the published list names any other path (another addon, WTF, a parent folder)
- THEN the updater refuses the whole list

#### Scenario: Server not reachable
- WHEN the owner's PC is off or Tailscale is not connected
- THEN the updater says so and lets the mate retry or start the game anyway

#### Scenario: Game already running
- WHEN an update is needed while WoW runs from that client folder
- THEN the updater asks to close it first and changes nothing until then

### Requirement: Optional addons
The owner SHALL be able to offer his other addons as packs, and a mate SHALL choose among them in a checklist, at the first
install and later. Nothing optional is installed without a tick. Ticked packs follow the owner's version.

#### Scenario: Tick a pack
- WHEN a mate ticks a pack
- THEN all its addon folders are installed, the choice is remembered, and later updates of that pack arrive by themselves

#### Scenario: Untick a pack
- WHEN a mate unticks a pack the updater installed
- THEN its folders are removed and every other addon stays

#### Scenario: The mate already has that addon
- WHEN a ticked pack holds a folder the mate installed without the updater
- THEN that copy is moved to ArpgUpdater\your-old-addons, not deleted

#### Scenario: Bad pack
- WHEN a pack names a Blizzard, Arpg or outside folder, or its zip holds such a path or a file type that is not an addon file
- THEN nothing is installed
