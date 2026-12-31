# Spec Delta

## Purpose

Perform vocal scratches with a DDJ-FLX4 and replay recorded gestures inside REAPER.

## ADDED Requirements

### Requirement: Sample cueing
The instrument SHALL accept a dropped WAV and allow cue selection on a zoomable waveform.

#### Scenario: Start a phrase
- **WHEN** the performer presses deck one cue after selecting a word
- **THEN** playback parks at that word with the gate closed and prior motion cleared

### Requirement: Platter response
The instrument SHALL follow signed platter movement at adjustable sensitivity while touched.

#### Scenario: Repeated movement
- **WHEN** the touched platter sends channel 1 CC 34 values 65, 65 and 63
- **THEN** the net target displacement is one forward tick

#### Scenario: Hold and release
- **WHEN** the performer stops moving the touched platter and then releases it
- **THEN** the sound settles to silence during the hold and resumes forward at normal speed on release

### Requirement: Fader cuts
The instrument SHALL provide adjustable cut-in and reversible fader direction.

#### Scenario: Cut during motion
- **WHEN** the performer closes and reopens the gate during forward playback
- **THEN** audio is muted during the cut and returns at the advanced position

### Requirement: Performance recall
The instrument SHALL restore sample reference, cue and controls with the project and support hardware-free rendering.

#### Scenario: Repeat a take
- **WHEN** a recorded cue, fader and scratch sequence plays twice from its beginning with the controller disconnected
- **THEN** both passes reproduce the same phrase position and cuts at corresponding times

#### Scenario: Missing source
- **WHEN** a project opens with its WAV missing
- **THEN** the instrument remains silent and offers relinking without losing cue or controls
