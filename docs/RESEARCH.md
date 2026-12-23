# Research: sound down a hose

## Sylvia Massy's version
From [Studio Go Boom, episode 3](https://www.youtube.com/watch?v=f_a9AAqynzE) (EarthQuaker Devices, 2021), read from its transcript.

- She opens a real Cooper Time Cube. The box is full of packing popcorn, with a garden hose inside: a speaker on one end, a microphone on the other. The time the sound takes to get through is the delay.
- She describes it as a doubling effect for vocals, heard on ELO and Queen records. Its weakness is that you can't change the delay: there is a short setting and a shorter one.
- Her own: a small ZT amp, a funnel, 25 ft of hardware-store hose, a 1960s Electro-Voice 649B lavalier, and duct tape.
- To improve it: put it in its own box or another room, and cut the hose until the delay is right.

The default preset, Hardware Store Trip, is this rig.

## The original
From the patent, [US 3,789,328](https://patents.google.com/patent/US3789328A/en), Putnam and Cooper, filed 1972. It never uses the product name; the inventors, the maker and the delay times match. Details below came through a summary of the patent page, not a line-by-line reading.

- 15.82 ft for 14 ms and 18.08 ft for 16 ms, at 1,130 ft/s. Joined, 30 ms. `EngineTests` checks all three.
- Beyond the microphone, about 4 ft of foam-packed tube swallows the sound so that it does not echo back. This is the SOCK.
- Tuning slugs, a 3 kHz compensator and shaped blocks flatten the response. This is TIDY UP.
- The patent names a Shure R-50 transmitter. [Universal Audio's history](https://www.uaudio.com/blogs/ua/cooper-time-cube-power) says SM57-type capsules at both ends, a 2 ft square plywood box, springs, and about 1,000 made.
- No source gave the bore, so Lab Tubing's 10 mm is a guess.

## What the model does
Each hose is a two-way waveguide with a speaker, a kink, up to eight holes and a microphone.

| Thing | Where it comes from |
|---|---|
| Delay | length / speed of sound |
| Speed in gas | square root of absolute temperature: air 343 m/s at 20 C, helium about 1,007, sulphur hexafluoride about 134 |
| Speed in water | the Korteweg equation, which includes how far the walls stretch: about 1,300 m/s in copper, 43 in soft vinyl |
| Loss of highs | friction and heat at the wall, rising with the square root of frequency and falling with bore |
| Wide pipes | above 1.84 c / (pi x bore) sound also travels sideways, so the highs are smeared |
| Kink | reflects part of the sound both ways, and hisses |

Theory: [Benade 1968](https://www.ece.uvic.ca/~bctill/papers/numacoust/Benade_1968.pdf), [Weston 1953](https://www.ece.uvic.ca/~bctill/papers/numacoust/Weston_1953.pdf). These turned up in a search; the formulas used are the standard textbook ones.

## Where it cheats
- 300 ft of real garden hose would lose around 100 dB at 1 kHz. Loss stops growing much past 14 m, as if there were booster pumps.
- The wet level is matched to the dry, as the original's line amp did.
- Each hose's character is exaggerated on purpose: extra resonances, chirp and echo for its material. With only the physics above, some pairs measured 0.3 dB apart and could not be told apart. Now the closest two are about 4 dB apart, and the average is about 9.
- Air, helium, heavy gas and water use real speeds of sound. Steam, laughing gas and ice are close. Bubbly lemonade, sand and jelly are picked from a wide range, honey follows the water formula, and bees are bees. The tones, fizz, crunch and buzz are invented.
- A hose cut to a note is half a wavelength long, which is real. That any hose rings for up to three seconds, with smoother walls, is not. The length is corrected for the delay of the model's own filters; the tests find every hose within 8 cents.
- In the garden, the fence is fourteen pickets at their real distances, so a clap comes back as a chirp, as it does by a real fence. The shed, the house and the tail are made up. Crickets chirp faster when it is warm, as real ones do; the rate is only roughly right.
- Delay stops at ten seconds, whatever the length.
- Wall softness, end reflections, ridge smearing and the speaker and microphone voicings are judged, not measured.

## Next, if wanted
Measure real hoses. Play a sweep through each, record it, and fit loss, reflection and resonances to the recording.
