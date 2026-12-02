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

Notes: Jim - 11-30

**FIXED** only the first song mode can be completed. the subsequent modes go on until drain. For the life of me I cant find this... I did lower the cash out number to 2 for testing but it did not change the function.

**DONE** once the dolly targets are complete once the LAMP_1K_DOLLY_TARGET should light and additional hits should score acordingly. resets per ball

**DONE** once the parton lower letters are complete the LAMP_5K_PARTON_SAUCER should light and additional hits should score acordingly. should not reset per ball

it always shows the score on the next player display even in unstructured play, which is interesting but confusing

the song mode number should display in the credits display always... that way you know what it is if you want to change it.

Should you be able to repeat the song modes? or have to do them all once to start wizard mode?

should there be a separate spinner count mode? Or which I think... the spinner song mode modified to increase bonus value every x spins or something with a cap. so 100 for the the first 10 then 200 to 20 and so on till it caps at 1000.

should song modes have a timer? ends when song ends with a cash out.

Does a skill shot make sense? I don't know what to do with it...

this is my mind dump for today...