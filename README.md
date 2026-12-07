# ExampleMachine  
  
Reworking the rules for Bally Dolly Parton pinball machine

Ideas:
Base game: background song, more mellow than the mode songs. scoring basically as original game. first drop lights spinner.increase score for spinner and maybe double the count? call outs, all the callouts...

Completing "DOLLY" targets lights "D" on playfield and each additional time you get 1 more letter to complete lower DOLLY. holds over for game

Top scaucer lights scroll "PARTON" landing in scaucer lights the letter for lower PARTON. holds over for game

Spinner count mode, complete for score frenzy or something

Song based modes: target behind drop targets select mode, different song plays for every mode. during mode hitting specific shots is more valuable. Targets, Spinner, Pops, scaucer. need to figure out what "complete" is for each mode. complete bonun available at bottom right shot.

Complete everything for wizard?

There are some not used lights availbe on the light matrix so maybe the complete mode needs a light? and the lower left "change mode" needs one.

See if its possible to light just individual segments on the led displays to spell "5on9 1, 2, 3, 4, ..."

Notes: Jim - updated 12-6

**FIXED** only the first song mode can be completed. this is fixed but id like to change the order of operations. it should end, say "completed" call out, then count bonus and play applause sond.

it always shows the score on the next player display even in unstructured play, which is interesting but confusing. ok, not always... it just seems to be glitchy i guess.

the song mode number should display in the credits display always... that way you know what it is if you want to change it. these numbers are currently 0-4 but should display as 1-5

if a song mode jackpot is collected then the mode cannot repeat. unless all of them are completed. the next "song mode" is the wizard mode "White Stripes Jolene". Maybe the wizard mode is all the song modes running at the same time and the jackpot collect would end it and reset the modes.

after playing for a while i think the song modes need to be more valuable. scores seem low vs effort.

Spinner song mode: (Spinner light blinks fast)
1000 for 1 - 10 spins
1500 for 11 - 20
2000 for 21 - 30
2500 for 31 - 40
3000 for 41 plus
Inline targets multiply bonus (This is what its doing now i believe)

Inline drop song mode: (Play Lamp animation pointing toward inline drops)
Drop 1 - 2000
Drop 2 - 4000
Drop 3 - 6000
Drop 4 - 8000
Super Star Target - lights the 2x
Repeats but 3x and then 5x

Pop Bumper mode: (Play lamp animation pointing toward pops)
1000 each hit
Inline targets multiply bonus (This is what its doing now i believe)

DOLLY targets mode: (Blink the DOLLY lamps)(Can't collect letters for standard bonus during mode)
3000 each hit
Inline targets multiply bonus (This is what its doing now i believe)

PARTON saucer mode: (Blink the PARTON lamps)(Can't collect letters for standard bnus during mode)
3000 each hit
Inline targets multiply bonus (This is what its doing now i believe)

Ending song modes:
when a song mode jackpot is collected
the song ends without a jackpot collect. jackpot value is lost.
Drain

Completing song mode:
Only when a jackpot is collected

Remove skill shot code. It feels shoe-horned in. I don't see a good use case for it.