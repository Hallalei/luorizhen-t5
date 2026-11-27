export * from './types.js';
export * from './moves.js';
export * from './species_early.js';
export * from './species_wild.js';
export * from './species_legends.js';

import { SPECIES_EARLY } from './species_early.js';
import { SPECIES_WILD } from './species_wild.js';
import { SPECIES_LEGENDS } from './species_legends.js';

export const SPECIES = {
  ...SPECIES_EARLY,
  ...SPECIES_WILD,
  ...SPECIES_LEGENDS,
};

export const ALL_SPECIES = SPECIES;

export const SPECIES_ORDER = [
  ...Object.keys(SPECIES_EARLY),
  ...Object.keys(SPECIES_WILD),
  ...Object.keys(SPECIES_LEGENDS),
];
