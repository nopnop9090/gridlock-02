// GRIDLOCK '02 - what is drawn over the picture for whoever holds a weapon; the cross hairs themselves are Player::sight
#pragma once

void ammoSticker(float xr, float y);  // rounds loaded and in the pockets, by the weapon in the corner: its right edge, middle of the letters
float classRow(float yb);      // the eight classes for a moment after a change, ending at yb; returns the height it needs
