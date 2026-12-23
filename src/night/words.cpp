// GRIDLOCK '02 - what is said, sprayed and broadcast about it. Nobody explains anything.
#include "night/words.h"

#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};
#define WORDS(name, ...)                     \
  const char *const name[] = {__VA_ARGS__}; \
  const int name##_N = (int)(sizeof name / sizeof *name);

SAY(L_NIGHTFALL, "It's dark. Why is it DARK?", "Get inside! GET INSIDE!", "Not again. Not again. Not again.", "Leave the car! LEAVE IT!", "Don't say it! Do NOT say it!",
    "It's early. It's too EARLY.", "Lock the door! Lock ALL the doors!", "Where's my kid? WHERE'S MY KID?", "It's over the river. I saw it over the river.",
    "Don't look up!", "I had tickets tonight!", "The super said it was only a rumor!", "Run, you idiot!", "Oh, that is NOT weather.", "My mother was right about this town!",
    "Taxi! TAXI! ...Forget it.")

SAY(L_RUMOUR, "You hear about the Bijan?", "We don't say that word in this store.", "My super painted over it. It came back.", "Somebody wrote it on the INSIDE of the window.",
    "My cousin looked at it. He's in Ohio now. He won't come out of Ohio.", "They took the poster down. The wall's still doing it.", "I sleep with the TV on. The TV said it.",
    "It's closer than yesterday. Ask the pigeons.", "Con Ed says it's a transformer. Sure. A transformer.", "I'm not superstitious. I just don't look west.",
    "Four doormen quit. Same night.", "The dog won't walk past Tenth.", "Rent's down on that side. Don't ask.", "Do you smell pennies?", "You ever see a hole in the sky?",
    "The priest said buy batteries.", "It turned. I was looking right at it and it TURNED.", "We had a word for it. We stopped using it.")

WORDS(W_RADIO_SOON, "...sunny, high of sixty-one, and residents are asked to be home in one minute. That is not part of the weather.",
      "Traffic is light on the bridge. Traffic is very light on the bridge. One minute, New York.", "This is a reminder about the doors. One minute.",
      "We interrupt this song. You know why. One minute.")
WORDS(W_RADIO_BEGIN, "This is it. Lock up. We will play music for as long as the building holds.", "Do not look up. Do not say it. We'll be back after this.",
      "All stations. It is night. It is not night. Go home.", "If you are hearing this outside, that was your first mistake.")
WORDS(W_RADIO_NIGHT, "...it is over the river. It is over the river. It is not over the river any more...", "...caller, please don't say it on the air. Caller. CALLER...",
      "...the time is wrong. Repeat, the time is wrong...", "...if it knows your street it is too late to move...", "...the Bijan the Bijan the Bi--  And now, sports...",
      "...stay away from anything tall. Stay away from anything that was tall yesterday...", "...we lost the Jersey transmitter. We lost Jersey...",
      "...they come up when it leans in. When it leans in, you run...", "...this is not a test. The test was Tuesday. Nobody passed...",
      "...nine out of ten New Yorkers are not listening...")
WORDS(W_RADIO_DAWN, "Good morning, New York. Alternate side parking is in effect.", "And we're back. Nobody mention it. Traffic on the threes.",
      "It's six fifty-four. Whatever you did, wash your hands. Here's jazz.", "Sanitation asks you to leave the ash by the curb.")
WORDS(W_SENSE, "Something leans in.", "The street lights bend toward it.", "You are being counted.", "It is closer than yesterday.", "Your fillings hum.",
      "For a moment you cannot find the moon.", "Somebody, somewhere, has said it out loud.", "It has turned around.", "The buildings hold their breath.",
      "Every window on the block goes a little blacker.", "It smells like pennies.")
WORDS(W_PAGER, "PAGER: 911 911 IT KNOWS THE STREET", "PAGER: DO NOT SAY IT", "PAGER: IT IS CLOSER THAN YESTERDAY", "PAGER: THE BIJAN THE BIJAN THE BIJAN",
      "PAGER: DID YOU LOOK UP", "PAGER: BUY BATTERIES", "PAGER: 47TH AND NOWHERE")
WORDS(W_LOST, "They found you by the hydrant. Mostly you.", "The nurse asked what happened. You said: Tuesday.", "It leaned in. You leaned back. It won.",
      "Somebody dragged you in here. Nobody signed for it.", "You will be fine. The other shoe is still out there.")
WORDS(W_WON, "Nobody will talk about it.", "The city forgets by nine.", "It has not gone. It has only turned away.", "Go get a bagel.", "The Post calls it a gas leak.")
