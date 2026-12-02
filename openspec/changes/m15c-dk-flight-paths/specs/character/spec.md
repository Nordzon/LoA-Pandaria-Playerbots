## ADDED Requirements
### Requirement: Level-1 Death Knights discover flight paths
While Death Knights start at level 1, a Death Knight SHALL NOT get the class rule's old-continent flight paths at creation,
login or level-up; it SHALL know only the flight points every character of its faction starts with, plus those it discovers.

#### Scenario: New Death Knight
- WHEN a new Death Knight is created and logs in (test-dk.ps1, tests 75a/b/c)
- THEN `.arpg dk info` shows taxi_nodes below 30 (the class rule gave over 100)
