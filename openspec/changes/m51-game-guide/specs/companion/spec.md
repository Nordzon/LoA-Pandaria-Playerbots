## ADDED Requirements
### Requirement: In-game guide
The client SHALL offer a guide that explains this server's changes and starter steps in a searchable catalogue.

#### Scenario: Reading a page
- **WHEN** the player clicks "?" or types /guide and picks a topic
- **THEN** its page is shown, with links to related pages and buttons for the windows it mentions (test-guide-addon.py)

#### Scenario: Searching
- **WHEN** the player types words in the search box
- **THEN** only pages containing all of them stay in the catalogue (test-guide-addon.py)

#### Scenario: New character
- **WHEN** a character that never opened the guide logs in
- **THEN** one chat line says how to open it (test-guide-addon.py)
