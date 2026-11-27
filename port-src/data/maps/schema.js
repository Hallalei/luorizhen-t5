// 声明式地图扩展器与全境拓扑校验器（供第 1 层 src/data/maps/ 复用）

export const BORDER_BIOMES = ['forest', 'canyon', 'ocean', 'rift', 'interior'];

export const BIOME_PRESETS = {
  town: { bg: 'lawn', music: 'town', borderBiome: 'forest', void: '#6b4f35' },
  courtyard: { bg: 'lawn', music: 'town', borderBiome: 'forest', void: '#4a3828' },
  cellar: { bg: 'office', music: 'town', borderBiome: 'interior', void: '#120d0a' },
  hotspring: { bg: 'lawn', music: 'town', borderBiome: 'forest', void: '#2b442a' },
  mine: { bg: 'factory', music: 'town', borderBiome: 'rift', void: '#100c14' },
  forest: { bg: 'lawn', music: 'town', borderBiome: 'forest', void: '#2b442a' },
  lake: { bg: 'beach', music: 'town', borderBiome: 'forest', void: '#395a63' },
  canyon: { bg: 'lawn', music: 'town', borderBiome: 'canyon', void: '#5c3c24' },
  gym_thunder: { bg: 'gym1', music: 'gym', borderBiome: 'interior', void: '#120d0a' },
  gym_redrock: { bg: 'gym2', music: 'gym', borderBiome: 'canyon', void: '#3c2618' },
  harbor: { bg: 'beach', music: 'town', borderBiome: 'ocean', void: '#3a2e24' },
  beach: { bg: 'beach', music: 'town', borderBiome: 'ocean', void: '#2a6a98' },
  hall: { bg: 'stage', music: 'town', borderBiome: 'interior', void: '#120d0a' },
  gym_wind: { bg: 'stage', music: 'gym', borderBiome: 'ocean', void: '#141c24' },
  rift: { bg: 'lawn', music: 'town', borderBiome: 'rift', void: '#1a151c' },
  lava: { bg: 'factory', music: 'gym', borderBiome: 'rift', void: '#1a1010' },
  crater: { bg: 'lab', music: 'gym', borderBiome: 'interior', void: '#120d0a' },
  echo: { bg: 'expo', music: 'town', borderBiome: 'rift', void: '#120d18' },
  interior: { bg: 'office', music: 'town', borderBiome: 'interior', void: '#120d0a' },
};

export function defineMap(spec) {
  if (!spec || !spec.id) throw new Error('defineMap: 缺少地图 id');
  const rows = spec.rows;
  if (!Array.isArray(rows) || !rows.length) {
    throw new Error(`defineMap(${spec.id}): rows 不能为空`);
  }
  const w = rows[0].length;
  const h = rows.length;
  for (let y = 0; y < h; y++) {
    if (typeof rows[y] !== 'string' || rows[y].length !== w) {
      throw new Error(`defineMap(${spec.id}): 第 ${y} 行长度 ${rows[y] && rows[y].length} 与首行 ${w} 不一致`);
    }
  }

  const preset = BIOME_PRESETS[spec.biome] || BIOME_PRESETS.forest;
  const borderBiome = spec.borderBiome || preset.borderBiome || 'forest';
  if (!BORDER_BIOMES.includes(borderBiome)) {
    throw new Error(`defineMap(${spec.id}): 未知 borderBiome=${borderBiome}`);
  }

  const objects = (spec.objects || []).slice();
  const seenPos = new Set(objects.map((o) => `${o.x},${o.y}:${o.talk || o.run || o.kind || ''}`));

  for (const s of spec.signs || []) {
    const key = `${s.x},${s.y}:${s.talk || s.run || ''}`;
    if (!seenPos.has(key)) {
      seenPos.add(key);
      objects.push(Object.assign({}, s));
    }
  }

  const spots = (spec.spots || []).slice();
  for (const sp of spots) {
    if (sp.talk || sp.run || sp.text) {
      const key = `${sp.x},${sp.y}:${sp.talk || sp.run || sp.kind || ''}`;
      if (!seenPos.has(key)) {
        seenPos.add(key);
        objects.push(Object.assign({}, sp));
      }
    }
  }

  return Object.assign({}, spec, {
    w,
    h,
    bg: spec.bg || preset.bg,
    music: spec.music || preset.music,
    void: spec.void || preset.void,
    biome: spec.biome || 'forest',
    borderBiome,
    warps: spec.warps || [],
    doors: spec.doors || [],
    houses: spec.houses || [],
    npcs: spec.npcs || [],
    objects,
    spots,
    triggers: spec.triggers || [],
    cliffs: spec.cliffs || [],
    mineGate: spec.mineGate || null,
    trees: spec.trees || [],
    bridges: spec.bridges || [],
    lights: spec.lights || [],
    furnishings: spec.furnishings || [],
  });
}

export function validateMaps(maps, solidSet = null, spawn = null) {
  const errors = [];
  const ids = Object.keys(maps || {});
  const isSolid = (m, x, y) => {
    if (y < 0 || y >= m.rows.length) return true;
    const r = m.rows[y];
    if (x < 0 || x >= r.length) return true;
    return solidSet ? solidSet.has(r[x]) : false;
  };

  if (spawn) {
    const sm = maps[spawn.map];
    if (!sm) errors.push(`出生地图不存在: ${spawn.map}`);
    else if (isSolid(sm, spawn.x, spawn.y)) errors.push(`出生点不可通行: ${spawn.map}(${spawn.x},${spawn.y})`);
  }

  for (const id of ids) {
    const m = maps[id];
    const w = m.rows[0].length;
    const h = m.rows.length;
    for (let y = 0; y < h; y++) {
      if (m.rows[y].length !== w) errors.push(`地图 ${id} 第 ${y} 行宽度异常`);
    }
    if (!BORDER_BIOMES.includes(m.borderBiome)) {
      errors.push(`地图 ${id} borderBiome=${m.borderBiome} 非法`);
    }
    for (const wp of [...(m.warps || []), ...(m.doors || [])]) {
      const tm = maps[wp.to];
      if (!tm) {
        errors.push(`地图 ${id}(${wp.x},${wp.y}) 指向未知目标 ${wp.to}`);
        continue;
      }
      if (isSolid(tm, wp.tx, wp.ty)) {
        errors.push(`地图 ${id}(${wp.x},${wp.y}) 落点 ${wp.to}(${wp.tx},${wp.ty}) 为固体`);
      }
    }
    for (const dir of Object.keys(m.edges || {})) {
      const ed = m.edges[dir];
      const tm = ed && maps[ed.to];
      if (!tm) errors.push(`地图 ${id} edges.${dir} 指向未知目标 ${ed && ed.to}`);
      else if (isSolid(tm, ed.x, ed.y)) errors.push(`地图 ${id} edges.${dir} 落点 ${ed.to}(${ed.x},${ed.y}) 为固体`);
    }
    for (const cl of m.cliffs || []) {
      if (cl.x < 0 || cl.x + cl.w > w || cl.y < 0 || cl.y + 3 > h) {
        errors.push(`地图 ${id} cliff (${cl.x},${cl.y},w=${cl.w}) 越界`);
      }
      if (cl.stairX != null) {
        for (let sx = cl.stairX; sx <= cl.stairX + 1; sx++) {
          for (let sy = cl.y; sy <= cl.y + 2; sy++) {
            if (isSolid(m, sx, sy)) errors.push(`地图 ${id} cliff 阶梯 (${sx},${sy}) 不可通行`);
          }
        }
      }
    }
    if (m.mineGate) {
      const g = m.mineGate;
      if (g.x < 0 || g.x + 3 > w || g.y < 0 || g.y + 3 > h) {
        errors.push(`地图 ${id} mineGate (${g.x},${g.y}) 越界`);
      }
    }
    for (const br of m.bridges || []) {
      if (br.x < 0 || br.x + br.w > w || br.y < 0 || br.y + br.h > h) {
        errors.push(`地图 ${id} bridge (${br.x},${br.y},${br.w}x${br.h}) 越界`);
      }
      for (let bx = br.x; bx < br.x + br.w; bx++) {
        for (let by = br.y; by < br.y + br.h; by++) {
          if (isSolid(m, bx, by)) errors.push(`地图 ${id} bridge (${bx},${by}) 应为可通行桥面`);
        }
      }
    }
    for (const tr of m.trees || []) {
      if (tr.x < 0 || tr.x >= w || tr.y < 0 || tr.y >= h) errors.push(`地图 ${id} tree (${tr.x},${tr.y}) 越界`);
    }
    for (const lt of m.lights || []) {
      if (lt.x < 0 || lt.x >= w || lt.y < 0 || lt.y >= h) errors.push(`地图 ${id} light (${lt.x},${lt.y}) 越界`);
    }
    for (const fu of m.furnishings || []) {
      if (fu.x < 0 || fu.x >= w || fu.y < 0 || fu.y >= h) errors.push(`地图 ${id} furnishing (${fu.x},${fu.y}) 越界`);
    }
  }
  return { ok: errors.length === 0, errors };
}
