###### "Start" State Instructions ######
> When the game is first initialised, the LED should emit a yellow light, indictaing the "start" state of the game
> During the "start" state, hold down any part of the slider for 2 seconds to start the game/ enter the "play" state
###### "Play" State Instructions ######
> The LED should turn off after immediately entering the "play" state
> The LED should then flash the colours in the sequence up to the number of rounds played, then emit an aqua blue light
> The aqua blue light indicates that the slider is waiting for player input
> In this state, hold down the appropriate side of the slider for the corresponding colour:
>> Red --> extreme left
>> Green --> centre
>> Blue --> extreme right
> Hold down the slider for 1 second, during which the LED will emit the corresponding colour but does not accept it as input yet
> If the player's finger position switches to another colour, they will have to hold it down for another second to proceed
> After the input is accepted the LED should turn off, and then either: 
>> If end of the input sequence --> The colour sequence plays again with an extra random colour at the end
>> If not end of the input sequence --> The LED emits the aqua light again to wait for the next input
> If the player gets a colour wrong at any round, the LED should flash an orange light four times to indicate "game over"
> If the player manages to win all rounds, the LED should go through the chromatic spectrum 10 times
>> Theres like 50 rounds with decreasing intervals between flashes tho, good luck with that :)
> Then the LED should flash a magenta light four times to indicate the game is ended
> After that the game goes back to the "start" state
