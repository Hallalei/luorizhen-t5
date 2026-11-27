import { CH0_STORY } from './ch0_arrival.js';
import { CH1_STORY } from './ch1_redsand.js';
import { CH2_STORY } from './ch2_saltbay.js';
import { CH3_STORY } from './ch3_rift.js';
import { MYSTERY_STORY } from './mysteries.js';
import { HEART_EVENTS, HEART_STORY } from './heart_events.js';

export { HEART_EVENTS };

export const STORY = {
  ...CH0_STORY,
  ...CH1_STORY,
  ...CH2_STORY,
  ...CH3_STORY,
  ...MYSTERY_STORY,
  ...HEART_STORY,
};
