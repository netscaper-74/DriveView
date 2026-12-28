# Changelog

## 3.0.1

- Fixed: in third person, with **Looking into corners** on, hair and beards came loose from the head in a corner and floated beside the car, yours and everybody else's. The game places hair from its own camera, which DriveView does not move; hair now follows the picture
- Camera centring had the same fault, by a few centimetres
- Tested outside the game only: tell me if you still see it

Thanks to **skully172**, who found it and worked out exactly when it happens.

## 3.0.0

A new number for the third big step of DriveView: first the driving camera, then the camera centring, now the third person camera. The mod itself is the same as 0.1.4, so there is no need to update if you already have that one.

What came with this step, thanks to **Benbass** and their feedback:

- Looking into corners from outside: the camera swings around the car, up to 25 degrees
- Back behind the car: the camera comes back by itself once you let go of the right stick or the mouse
- Braking from outside: the narrower view has its own switch, and the view can dip a little

Still tested outside the game only for these. I take all feedback, so keep it coming.

## 0.1.4

- Braking in third person has its own two lines on the **Third person camera** page: the narrower view, on or off apart from the one with speed, and the small dip of the view, until now for first person only
- Nothing changes until you touch them: the narrower view stays as you had it, and the dip is off
- Still tested outside the game only. Thanks again to **Benbass**: I take all feedback, so keep it coming

## 0.1.3

Thanks to **Benbass** for the feedback behind this version. I read and take all feedback, so keep it coming.

- New page, **Third person camera**
- Looking into corners from outside: the camera swings around the car, up to 25 degrees, and the car stays where it is on the screen
- Back behind the car: once you let go of the right stick or the mouse, the camera comes back by itself, after 0.5 to 5 seconds and at the speed you choose
- Both are off by default. They are tested outside the game only so far: tell me how it goes

## 0.1.2

- New page, **Camera centring**: in some cars the game puts the first-person camera a little to the side of the steering wheel. Move it left or right by hand, up to 15 cm, or let the mod measure it in each car
- Both are off by default, and only act for the driver of a car, in first person

## 0.1.1

- One On/Off switch for the whole mod, first line of the menu. Off gives back the game's own view, field of view and reflections at once, and keeps your settings
- **Off when you install it**: press F6 and set DriveView to On. If you already had 0.1.0, it stays on
- Default settings no longer touches that switch

## 0.1.0

First version.

- In first person, the view turns into the corner; strength (apart for cars and motorcycles), quickness, return and starting speed can be set
- Smoothness calms quick left-rights, and a dead zone ignores small corrections of the steering
- Field of view on foot and driving, in first and third person, and wider with speed
- First or third person chosen in the menu, on foot, in a car and on a motorcycle; the launcher's F7 keeps working
- Under hard braking the view closes in and dips a little; level horizon on motorcycles
- Experimental: weaker sun reflections in first person at the wheel, off by default (needs VISE)
- Indicators, brake lights and radio volume switched on and off from the menu, with LoronsoDev's Auto Indicators, Immersive Lights and Radio Volume
- Menu on F6, or L1 + R1 + D-pad up, in English and French
- Works with VISE (Clancy, Tequila, VODKA, Vodka Continued, LarpMoreBetter) and ViceHook (Victory Bogdy)
