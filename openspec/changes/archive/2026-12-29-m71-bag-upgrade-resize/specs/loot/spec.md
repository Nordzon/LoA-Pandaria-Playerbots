## ADDED Requirements
### Requirement: Upgraded bags show their new slots
A bag upgrade SHALL give the player a new bag object with the contents, their positions and the item lock of the old one.
#### Scenario: Contents and lock
- WHEN a bag with items and an item lock is upgraded
- THEN every item is in the same slot of the upgraded bag, and the upgraded bag is locked
#### Scenario: New slots (manual, real client)
- WHEN a bag is upgraded
- THEN the client shows the new slots without a relog
