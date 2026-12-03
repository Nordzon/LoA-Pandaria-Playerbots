## ADDED Requirements

### Requirement: Custom item records reach the client at every login
The server SHALL date the login hotfix list so the client re-checks our custom item records at every login
(`Arpg.Hotfix.FreshOnLogin`), so a client cache that lost them repairs itself without a server change.

#### Scenario: Damaged client cache
- WHEN a client whose cache lost our item records logs in
- THEN it receives the records again and custom items show their names and icons instead of "?"
