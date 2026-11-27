import { BORDER_BIOMES, BIOME_PRESETS, defineMap, validateMaps } from './schema.js';
import { route1, tower, b1, ROUTE1_PLOTS } from './ring1_sunset.js';
import { backhill, mine1, westwood, reedlake } from './ring1_outskirts.js';
import { wild1, gym1, route2, gym2 } from './ring2_redsand.js';
import { hk_street, hk_beach, hk_hall, hk_gym } from './ring3_saltbay.js';
import { sz_street, sz_market, sz_mold, sz_lab, sz_hall } from './ring4_rift.js';

export { ROUTE1_PLOTS, BORDER_BIOMES, BIOME_PRESETS, defineMap, validateMaps };

export const MAPS = {
  route1,
  tower,
  b1,
  backhill,
  mine1,
  westwood,
  reedlake,
  wild1,
  gym1,
  route2,
  gym2,
  hk_street,
  hk_beach,
  hk_hall,
  hk_gym,
  sz_street,
  sz_market,
  sz_mold,
  sz_lab,
  sz_hall,
};

export const SPAWN = {
  map: 'route1',
  x: 6,
  y: 9,
  dir: 'down',
};

export const SOLID_TILES = new Set([
  'W', 'w', 'L', 'H', 'R', 'B', 'G', 'C', 'I', 'p', 'i', 'Q', 'Z',
  '<', '>', '[', ']', '$', '#', '~', '%', ';', '-',
  'Y', 'f', 'F', 'n', 'N', 'V', 'k', 'D', 'd', 'P', 'K', 'U', 'S', 'T', 'b', 'X', 'M',
  'q', 'x', 'r', 't', 'y', 'v', 'J', 'j', '3', '5', '6', '8', '9', '@', '?',
]);

export const SOLID = SOLID_TILES;

export const ENC_TILES = new Set(['"', 'm', 'u', '1']);

export function isSolidTile(ch) {
  return SOLID_TILES.has(ch);
}

export function isEncTile(ch) {
  return ENC_TILES.has(ch);
}
