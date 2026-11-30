"""Fit worn outfit pieces to the mounted Venus Body for Damiane.

For each part, the installed mesh is found (DMM's mounted mods in load order, then
the game's own archives). The tool tests which installed Damiane body the piece fits
best, moves it from that body to Venus with a smoothed body-difference field, pushes
out any remaining clipping, and can pull in snug areas made for a bigger body. Every
result is checked before it is written. Output is a local DMM mod made on this
computer from installed files; it is not for redistribution.
"""
from __future__ import annotations
import argparse, hashlib, json, os, re, struct, sys, tempfile, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_GAME = Path(r'C:\Program Files (x86)\Steam\steamapps\common\Crimson Desert')
DAMIANE_BODY = 'character/model/1_pc/2_phw/nude/phw_00_nude_00_0001_damian.pac'
GENERIC_BODY = 'character/model/1_pc/2_phw/nude/phw_00_nude_00_0001.pac'
OUTPUT_TITLE = 'Hex Appeal - Venus Fits (local)'
SKIP = ('/weapon/', '/13_hel/', '/nude/', '/head/')


def parse_args(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    src = p.add_mutually_exclusive_group(required=True)
    src.add_argument('--parts', nargs='+', help='Part (prefab) names, e.g. cd_phw_00_ub_00_2027.')
    src.add_argument('--witch', type=int, help="Use this witch's saved Wardrobe outfit from wardrobe-slots.txt.")
    src.add_argument('--job', type=Path, help='JSON job written by Hex Appeal.')
    src.add_argument('--all-refits', action='store_true', help='Refit again every piece already in the Venus Fits mod.')
    p.add_argument('--slots', type=Path, default=Path(os.environ.get('LOCALAPPDATA', '')) / 'HexAppeal' / 'wardrobe-slots.txt')
    p.add_argument('--game', type=Path, default=DEFAULT_GAME)
    p.add_argument('--output', type=Path, help='DMM mod folder to write (default: in DMM\'s mods folder).')
    p.add_argument('--result', type=Path, help='Write a JSON result here (for Hex Appeal).')
    p.add_argument('--summary', type=Path, help='Write one plain line per piece here (for Hex Appeal).')
    p.add_argument('--range-cm', type=float, default=18.0, help='How far from the body the outfit follows the body change (5-40).')
    p.add_argument('--gap-mm', type=float, default=3.0, help='Clearance kept between outfit and skin (0-10).')
    p.add_argument('--tighten', action=argparse.BooleanOptionalAction, default=False, help='Also pull in snug torso/leg areas that sit far off the skin (for outfits made on a bigger body that is not installed).')
    p.add_argument('--tighten-max-mm', type=float, default=20.0, help='Most an area may be pulled in (0-40).')
    p.add_argument('--research', help='Development research root (toolchain).')
    p.add_argument('--dry-run', action='store_true', help='Analyse only; write nothing.')
    p.add_argument('--ignore-mod', action='append', default=[], help='Mounted DMM entry to treat as absent (repeatable).')
    a = p.parse_args(argv)
    if a.job:
        job = json.loads(a.job.read_text(encoding='utf-8-sig'))
        a.parts = job.get('parts') or []
        for key in ('range_cm', 'gap_mm', 'tighten', 'tighten_max_mm', 'dry_run', 'all_refits'):
            if key in job: setattr(a, key, job[key])
        if job.get('output'): a.output = Path(job['output'])
        if job.get('result') and not a.result: a.result = Path(job['result'])
        if job.get('summary') and not a.summary: a.summary = Path(job['summary'])
        if job.get('game'): a.game = Path(job['game'])
    a.range_cm = min(max(float(a.range_cm), 5.0), 40.0)
    a.gap_mm = min(max(float(a.gap_mm), 0.0), 10.0)
    a.tighten_max_mm = min(max(float(a.tighten_max_mm), 0.0), 40.0)
    return a


def bootstrap(research):
    if research: os.environ['HEX_APPEAL_RESEARCH'] = research
    sys.path.insert(0, str(HERE))
    import logging; logging.disable(logging.CRITICAL)
    from development_paths import TOOLCHAIN, use_toolchain
    use_toolchain()
    return TOOLCHAIN


class Sources:
    """Installed files by game path: DMM's mounted mods (last wins), then the game archive."""

    def __init__(self, game: Path, toolchain: Path, exclude: Path | None, ignore=()):
        import importlib.util
        spec = importlib.util.spec_from_file_location('hex_archive_reader', toolchain / 'cdumm' / 'paz_parse.py')
        self.reader = importlib.util.module_from_spec(spec); sys.modules[spec.name] = self.reader
        spec.loader.exec_module(self.reader)
        from core.crypto_engine import decrypt
        from core.compression_engine import decompress
        self.decrypt, self.decompress = decrypt, decompress
        self.game = game
        roots = [game / 'nexus_downloads' / 'dmm_update', game]
        self.dmm = next((r for r in roots if (r / 'config.json').is_file()), roots[0])
        config = json.loads((self.dmm / 'config.json').read_text(encoding='utf-8-sig')) if (self.dmm / 'config.json').is_file() else {}
        self.mods_dir = Path(config.get('modsPath') or self.dmm / 'mods')
        self.layers: dict[str, list[tuple[str, Path, Path]]] = {}
        self.order: list[str] = []
        self.excluded: set[Path] = set()
        # DMM's load order: later entries win; per-file overrides pick a mod for one file.
        active = list(config.get('activeBrowserMods') or [])
        ordered = [e[8:] for e in config.get('definitiveLoadOrder') or [] if e.startswith('browser:') and e[8:] in active]
        entries = ordered + [e for e in active if e not in ordered]
        self.active = set(active)
        self.overrides = {k.lower(): v for k, v in (config.get('browserFileOverrides') or {}).items()}
        for entry in entries:
            folder = (self.mods_dir / entry)
            if not folder.is_dir() or entry in ignore: continue
            self.order.append(entry)
            root = folder.resolve()
            for path in folder.rglob('*'):
                if not path.is_file(): continue
                rel = path.relative_to(folder).as_posix().lower()
                at = rel.find('character/')
                if at < 0 or (at and rel[at - 1] != '/'): continue
                self.layers.setdefault(rel[at:], []).append((entry, path, root))
        if exclude: self.exclude(exclude)
        self.index = None

    def exclude(self, folder: Path):
        """Treat a mod folder (Hex Appeal's own refit output) as absent, so pieces are refit from their originals."""
        self.excluded.add(Path(folder).resolve())

    @property
    def files(self) -> dict[str, Path]:
        return {k: v[1] for k, v in ((k, self._winner(k)) for k in self.layers) if v}

    def _winner(self, key):
        chosen = self.overrides.get(key)
        if chosen:
            for entry, path, root in self.layers.get(key, []):
                if (entry == chosen or entry.startswith(chosen + '/')) and root not in self.excluded: return entry, path, root
        for entry, path, root in reversed(self.layers.get(key, [])):
            if root not in self.excluded: return entry, path, root
        return None

    def _archive(self):
        if self.index is None:
            self.index = {e.path.lower(): e for e in self.reader.parse_pamt(str(self.game / '0009' / '0.pamt'), full_paths=True)}
        return self.index

    def read(self, path: str) -> tuple[bytes, str] | None:
        key = path.lower()
        win = self._winner(key)
        if win: return win[1].read_bytes(), win[0]
        e = self._archive().get(key)
        if not e: return None
        with open(e.paz_file, 'rb') as f:
            f.seek(e.offset); data = f.read(e.comp_size if e.compressed else e.orig_size)
        if Path(key).suffix in ('.xml', '.app_xml', '.pac_xml', '.prefabdata_xml'):
            data = self.decrypt(data, os.path.basename(e.path))
        if e.compressed and e.compression_type:
            data = self.decompress(data, e.orig_size, e.compression_type)
        return data, 'game'

    def find_prefab(self, part: str) -> str | None:
        name = part.lower() + '.prefab'
        hits = [k for k in self.layers if k.startswith('character/bin__/prefab/') and k.endswith('/' + name) and self._winner(k)]
        if hits: return hits[-1]
        hits = [k for k in self._archive() if k.startswith('character/bin__/prefab/') and k.endswith('/' + name)]
        return hits[0] if hits else None

    def library_bodies(self) -> dict[str, Path]:
        found = {}
        for path in self.mods_dir.rglob('phw_00_nude_00_0001_damian.pac'):
            rel = path.relative_to(self.mods_dir)
            found[f'{rel.parts[0]}' + (f' / {rel.parts[1]}' if rel.parts[1].startswith('[') or rel.parts[1][:2].isdigit() else '')] = path
        return found


DMM_SUFFIX = re.compile(r'_\d+_[^_/]+_\d{4}-\d\d-\d\dT[^_/]+_[A-Za-z0-9]+')


def pretty(name: str) -> str:
    """Readable mod name: DMM's Nexus download suffix and underscores removed."""
    if not name: return ''
    if name == 'game': return 'Crimson Desert'
    return DMM_SUFFIX.sub('', name).replace('_', ' ').strip()


def piece_state(status: str) -> str:
    for prefix, state in (('left as is (this mesh type', 'unsupported'), ('refit', 'refit'), ('would refit', 'needs'), ('already fits', 'fits'), ('left as is', 'loose'),
                          ('kept original', 'kept'), ('skipped', 'skipped'), ('not found', 'missing'), ('mesh not found', 'missing')):
        if status.startswith(prefix): return state
    return 'error'


def pac_bytes(data: bytes) -> bytes:
    from core.compression_engine import _decompress_type1_par
    return data if data[:8] == b'PAR \x06\x01\x00\x00' else _decompress_type1_par(data)


def lod0(data: bytes):
    """LOD0 positions and faces of a PAC (all descriptors)."""
    import numpy as np
    from core.mesh_parser import _decode_pac_vertex_record
    from pac_lods import lod_layout
    data = pac_bytes(data)
    descs, layouts = lod_layout(data)
    points, faces, base = [], [], 0
    for layout in layouts:
        if layout['lod'] != 0 or not layout['vc']: continue
        if layout['stride'] != 40: raise ValueError(f"unsupported vertex layout (stride {layout['stride']})")
        desc = descs[layout['di']]
        p = [_decode_pac_vertex_record(data, layout['voff'] + i * layout['stride'], desc)[0] for i in range(layout['vc'])]
        f = np.asarray(struct.unpack_from('<' + 'H' * layout['ic'], data, layout['ioff'])).reshape(-1, 3)
        points.append(np.asarray(p, float).reshape(-1, 3)); faces.append(f + base); base += len(p)
    if not points: return np.zeros((0, 3)), np.zeros((0, 3), int)
    return np.concatenate(points), np.concatenate(faces)


def body_mesh(data: bytes):
    import numpy as np
    from core.mesh_parser import parse_mesh
    m = parse_mesh(pac_bytes(data), 'body.pac')
    subs = [(np.asarray(s.vertices, float), np.asarray(s.faces, int)) for s in m.submeshes]
    points, faces, base = [], [], 0
    for v, f in subs:
        points.append(v); faces.append(f + base); base += len(v)
    return {'subs': subs, 'points': np.concatenate(points), 'faces': np.concatenate(faces)}


def same_topology(a, b):
    return len(a['subs']) == len(b['subs']) and all(len(x[0]) == len(y[0]) and x[1].shape == y[1].shape and (x[1] == y[1]).all()
                                                    for x, y in zip(a['subs'], b['subs']))


class Surface:
    """Closest point, signed distance and normal on a triangle mesh."""

    def __init__(self, points, faces):
        import numpy as np
        from scipy.spatial import cKDTree
        self.t = points[faces]
        n = np.cross(self.t[:, 1] - self.t[:, 0], self.t[:, 2] - self.t[:, 0])
        self.n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-15)
        self.tree = cKDTree(self.t.mean(1))

    def query(self, points):
        import numpy as np
        dist, norm = [], []
        for s in range(0, len(points), 512):
            v = np.asarray(points[s:s + 512]); _, ids = self.tree.query(v, k=min(48, len(self.t)))
            t = self.t[ids]; p = v[:, None, :]
            a, b, c = t[:, :, 0], t[:, :, 1], t[:, :, 2]
            nn = self.n[ids]
            proj = p - np.sum((p - a) * nn, 2, keepdims=True) * nn
            ab, ac, w = b - a, c - a, proj - a
            d00, d01, d11 = (ab * ab).sum(2), (ab * ac).sum(2), (ac * ac).sum(2)
            d20, d21 = (w * ab).sum(2), (w * ac).sum(2)
            den = d00 * d11 - d01 * d01
            u = (d11 * d20 - d01 * d21) / np.maximum(den, 1e-20); ww = (d00 * d21 - d01 * d20) / np.maximum(den, 1e-20)
            ok = (u >= 0) & (ww >= 0) & (u + ww <= 1) & (den > 1e-18)
            cand = [np.where(ok[:, :, None], proj, np.inf)]
            for x, y in ((a, b), (b, c), (c, a)):
                e = y - x; fr = np.clip(((p - x) * e).sum(2) / np.maximum((e * e).sum(2), 1e-20), 0, 1)
                cand.append(x + fr[:, :, None] * e)
            cand = np.stack(cand, 2)
            sq = ((p[:, :, None, :] - cand) ** 2).sum(3)
            best = np.argmin(sq.reshape(len(v), -1), 1); ti, ci = best // 4, best % 4
            closest = cand[np.arange(len(v)), ti, ci]; n = nn[np.arange(len(v)), ti]
            dist.append(((v - closest) * n).sum(1)); norm.append(n)
        return np.concatenate(dist), np.concatenate(norm)


def vertex_normals(points, faces):
    import numpy as np
    n = np.zeros_like(points)
    fn = np.cross(points[faces[:, 1]] - points[faces[:, 0]], points[faces[:, 2]] - points[faces[:, 0]])
    for k in range(3): np.add.at(n, faces[:, k], fn)
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-15)


def spread(d):
    """Median absolute deviation of signed distances: low when a piece follows that body's shape."""
    import numpy as np
    return float(np.median(np.abs(d - np.median(d)))) if len(d) else float('inf')


def summary(d, required):
    """Clipping beyond the piece's own design, and the typical gap, for points near the body."""
    import numpy as np
    near = np.abs(d) < 0.04
    clip = near & (d < required - 0.001)
    gaps = d[near & (d > 0)]
    return {'clipping_points': int(clip.sum()), 'deepest_mm': round(float(max((required - d)[near].max(), 0) * 1000) if near.any() else 0.0, 1),
            'median_gap_mm': round(float(np.median(gaps) * 1000) if gaps.size else 0.0, 1), 'near_points': int(near.sum())}


def body_field(source, target, range_m):
    """Smoothed displacement field from the source body's shape to the target's (head held still)."""
    import numpy as np
    from scipy.spatial import cKDTree
    from scipy.ndimage import gaussian_filter, map_coordinates
    pts, delta = [], []
    for i, ((sv, _), (tv, _)) in enumerate(zip(source['subs'], target['subs'])):
        pts.append(sv); delta.append(tv - sv if i else np.zeros_like(sv))
    pts, delta = np.concatenate(pts), np.concatenate(delta)
    tree = cKDTree(pts)
    lo, hi, step = np.array([-0.65, -0.20, -0.65]), np.array([0.65, 2.10, 0.65]), 0.02
    axes = [np.arange(lo[i], hi[i] + step / 2, step) for i in range(3)]
    grid = np.stack(np.meshgrid(*axes, indexing='ij'), -1).reshape(-1, 3)
    d, j = tree.query(grid, k=12)
    w = 1 / np.maximum(d, 0.001) ** 2; w /= w.sum(1)[:, None]
    values = ((delta[j] * w[:, :, None]).sum(1) * np.exp(-(d[:, 0] / range_m) ** 2)[:, None]).reshape(*[len(a) for a in axes], 3)
    for i in range(3): values[..., i] = gaussian_filter(values[..., i], sigma=0.8)

    def apply(points):
        if not len(points): return points
        c = ((points - lo) / step).T
        return points + np.stack([map_coordinates(values[..., i], c, order=1, mode='nearest') for i in range(3)], -1)
    return apply


def corrections(points, faces, surface, required, gap_m, tighten, tighten_max_m):
    """Push out clipping the piece was not designed with; optionally pull snug-but-loose areas in. Smoothly."""
    import numpy as np
    d, n = surface.query(points)
    gn = vertex_normals(points, faces)
    near = np.abs(d) < 0.05
    nb = [set() for _ in range(len(points))]
    for a, b, c in faces:
        nb[a].update((b, c)); nb[b].update((a, c)); nb[c].update((a, b))
    nb = [np.fromiter(s, int) if s else np.zeros(0, int) for s in nb]

    def smooth(values, passes):
        v = values.copy()
        for _ in range(passes):
            v = np.array([v[i] if not len(x) else (v[i] + v[x].mean(0)) / 2 for i, x in enumerate(nb)])
        return v
    push = np.where(near & (d < required), required - d, 0.0)
    amount = push.copy()
    report = {'pushed_points': int((push > 0.0005).sum()), 'tightened_points': 0}
    if tighten:
        conform = (near & ((gn * n).sum(1) > 0.6)).astype(float)
        conform = smooth(conform[:, None], 4)[:, 0] > 0.6
        excess = d - gap_m
        pull = np.where(conform & (excess > 0.003) & (d < 0.04) & (push == 0), -np.minimum(excess, tighten_max_m), 0.0)
        amount = amount + pull
        report['tightened_points'] = int((pull < 0).sum())
        report['max_tighten_mm'] = round(float(-pull.min() * 1000) if (pull < 0).any() else 0.0, 1)
    vec = smooth(amount[:, None] * n, 6)
    for _ in range(3):  # smoothing must not undo the push
        d2, n2 = surface.query(points + vec)
        short = near & (d2 < required - 0.0002)
        if not short.any(): break
        vec[short] += (required[short] - d2[short])[:, None] * n2[short]
    report['max_push_mm'] = round(float(push.max() * 1000) if push.size else 0.0, 1)
    return vec, report


def correction_field(base_points, vectors):
    import numpy as np
    from scipy.spatial import cKDTree
    tree = cKDTree(base_points)

    def apply(points):
        if not len(points) or not len(base_points): return points
        d, j = tree.query(points, k=min(4, len(base_points)))
        d = np.atleast_2d(d); j = np.atleast_2d(j)
        w = 1 / np.maximum(d, 1e-5) ** 2; w /= w.sum(1)[:, None]
        v = (vectors[j] * w[:, :, None]).sum(1) * np.clip(1 - d[:, :1] / 0.02, 0, 1)
        return points + v
    return apply


def main(argv=None):
    a = parse_args(argv)
    try:
        return run(a)
    except BaseException as ex:
        if a.summary:
            a.summary.parent.mkdir(parents=True, exist_ok=True)
            a.summary.write_text(f"error\t{type(ex).__name__}: {ex}\n", encoding='utf-8')
        raise


def run(a):
    toolchain = bootstrap(a.research)
    import numpy as np
    from refit import build_one
    started = time.time()
    game = a.game
    src = Sources(game, toolchain, a.output, set(a.ignore_mod))
    output = a.output or (src.mods_dir / OUTPUT_TITLE)
    src.exclude(output)
    src.exclude(src.mods_dir / OUTPUT_TITLE)  # never refit Hex Appeal's own refits
    settings = {'range_cm': round(a.range_cm, 1), 'gap_mm': round(a.gap_mm, 1), 'tighten': bool(a.tighten),
                'tighten_max_mm': round(a.tighten_max_mm, 1)}
    records = Path(os.environ.get('LOCALAPPDATA', str(HERE))) / 'HexAppeal' / 'Refit'
    tag = hashlib.sha1(str(output.resolve()).lower().encode('utf-8')).hexdigest()[:8]
    manifest_file = records / f'refits-{tag}.json'
    history_file = records / f'refit-history-{tag}.json'
    manifest = json.loads(manifest_file.read_text(encoding='utf-8')) if manifest_file.is_file() else {}
    # Older test builds kept these inside the mod folder, where DMM showed them as an empty extra mod.
    for stray in ('refits.json', 'refit-report.json'):
        old = output / stray
        if old.is_file() and not a.dry_run:
            if stray == 'refits.json' and not manifest:
                try: manifest = json.loads(old.read_text(encoding='utf-8'))
                except ValueError: pass
            old.unlink()
    manifest = {k: v for k, v in manifest.items() if (output / 'files' / '0009' / k).is_file()}
    manifest_changed = False
    parts = list(a.parts or [])
    if a.all_refits:
        parts = sorted({v['part'] for v in manifest.values() if v.get('part')})
    if a.witch is not None:
        for line in a.slots.read_text(encoding='utf-8-sig').splitlines():
            cols = line.split('\t')
            if len(cols) >= 4 and cols[0] == str(a.witch) and cols[1] == 'C': parts.append(cols[3])
    result = {'tool': 'venus_refit', 'settings': {'range_cm': a.range_cm, 'gap_mm': a.gap_mm, 'tighten': bool(a.tighten),
              'tighten_max_mm': a.tighten_max_mm}, 'output': str(output), 'pieces': [], 'written': 0, 'in_game_tested': False}
    target_bytes = src.read(DAMIANE_BODY)
    if not target_bytes:
        raise SystemExit('No Damiane body is installed.')
    target = body_mesh(target_bytes[0]); target['label'] = f'Venus ({target_bytes[1]})'
    result['target_body'] = target['label']
    candidates = {'target': target}
    arch = src._archive().get(DAMIANE_BODY)
    if arch:
        with open(arch.paz_file, 'rb') as f:
            f.seek(arch.offset); raw = f.read(arch.comp_size if arch.compressed else arch.orig_size)
        if arch.compressed and arch.compression_type: raw = src.decompress(raw, arch.orig_size, arch.compression_type)
        candidates['Vanilla Damiane'] = body_mesh(raw)
    seen = {hashlib.sha256(target_bytes[0]).hexdigest()}
    for label, path in src.library_bodies().items():
        data = path.read_bytes(); h = hashlib.sha256(data).hexdigest()
        if h in seen: continue
        seen.add(h)
        try: candidates[label] = body_mesh(data)
        except Exception: continue
    candidates = {k: v for k, v in candidates.items() if k == 'target' or same_topology(v, target)}
    surfaces = {k: Surface(v['points'], v['faces']) for k, v in candidates.items()}
    result['candidate_bodies'] = [k for k in candidates if k != 'target']
    gap_m, range_m = a.gap_mm / 1000, a.range_cm / 100
    fields = {}
    done = set()

    def drop_old(model, piece):
        nonlocal manifest_changed
        old = output / 'files' / '0009' / model
        if a.dry_run or not old.is_file(): return
        old.unlink()
        manifest.pop(model, None); manifest_changed = True
        piece['removed_old_refit'] = True

    for part in parts:
        prefab = src.find_prefab(part)
        if not prefab:
            result['pieces'].append({'part': part, 'status': 'not found'}); continue
        data, owner = src.read(prefab)
        models = sorted({m.decode().lower() for m in re.findall(rb'character/model/[\w/\-\.]+?\.pac', data)})
        for model in models:
            if model in done: continue
            done.add(model)
            piece = {'part': part, 'model': model}
            result['pieces'].append(piece)
            if not model.startswith('character/model/1_pc/2_phw/') or any(s in model for s in SKIP):
                piece['status'] = 'skipped (not a body-fitted Damiane piece)'; continue
            got = src.read(model)
            if not got:
                piece['status'] = 'mesh not found'; continue
            raw, origin = got; piece['from'] = origin
            try:
                pts, fcs = lod0(raw)
            except Exception as ex:
                piece['status'] = f'left as is (this mesh type cannot be refit: {ex})'; continue
            d_target, _ = surfaces['target'].query(pts)
            near = np.abs(d_target) < 0.04
            if near.sum() < 30:
                piece['status'] = 'left as is (does not follow the body)'; continue
            # The body a piece was made on is the one it follows most consistently.
            dists = {'target': d_target}
            for k, s in surfaces.items():
                if k != 'target': dists[k] = s.query(pts)[0]
            # Compare snug areas where the bodies differ (chest, hips, thighs) with snug areas where they
            # agree: on the body a piece was made for, its thickness is the same in both.
            stack = np.stack(list(dists.values()))
            snug = np.abs(stack).min(0) < 0.02
            differ = stack.max(0) - stack.min(0)
            disc, calm = snug & (differ > 0.003), snug & (differ < 0.001)
            best, scores = 'target', {}
            if disc.sum() >= 30 and calm.sum() >= 30:
                signals = {}
                for k, v in dists.items():
                    shift = abs(float(np.median(v[disc]) - np.median(v[calm]))) * 1000
                    inside = abs(float((v[disc] < -0.002).mean() - (v[calm] < -0.002).mean())) * 100
                    signals[k] = {'shift_mm': round(shift, 2), 'spread_mm': round(spread(v[disc]) * 1000, 2), 'inside_gap_pct': round(inside, 1)}
                    # Weights set on known pieces: Venus-made (BlackWidow, Wave Diver, Venus refit pack)
                    # and DamiElf-made (Bladedancer) outfits. Points pushed inside only where the bodies
                    # differ are the clearest sign; loose skirts make the thickness shift less reliable.
                    scores[k] = (0.3 * shift + 0.3 * spread(v[disc]) * 1000 + 0.25 * inside) / 1000
                piece['signals'] = {('Venus' if k == 'target' else k[:40]): s for k, s in signals.items()}
                best = min(scores, key=scores.get)
                if best != 'target' and scores['target'] - scores[best] < 0.0015: best = 'target'
            else:
                piece['detection'] = 'not enough snug area where bodies differ; treated as made for Venus'
            piece['made_for'] = 'Venus' if best == 'target' else best
            piece['detect_mm'] = {('Venus' if k == 'target' else k): round(v * 1000, 2) for k, v in scores.items()}
            piece['evidence_points'] = {'differ': int(disc.sum()), 'agree': int(calm.sum())}
            # Keep the piece's own relation to its body: points designed to sit inside it (hidden by the
            # game's shrinking) may stay that deep; points outside it keep at least the clearance.
            d_source = dists[best]
            clearance = max(gap_m * 0.5, 0.001)
            required = np.where(d_source >= 0, np.minimum(d_source, clearance), d_source)
            before = summary(d_target, required)
            slot_ok = any(s in model for s in ('/9_upperbody/', '/10_lowerbody/'))
            field = None
            if best != 'target':
                if best not in fields: fields[best] = body_field(candidates[best], target, range_m)
                field = fields[best]
            elif not (a.tighten and slot_ok):
                piece['status'] = 'already fits Venus'; piece['before'] = before; drop_old(model, piece); continue
            moved = field(pts) if field else pts
            vec, corr = corrections(moved, fcs, surfaces['target'], required, gap_m, a.tighten and slot_ok, a.tighten_max_mm / 1000)
            piece['corrections'] = corr
            fix = correction_field(moved, vec)
            full = (lambda p, field=field, fix=fix: fix(field(p) if field else p))
            after_pts = full(pts)
            after = summary(surfaces['target'].query(after_pts)[0], required)
            piece['before'] = before; piece['after'] = after
            change = float(np.linalg.norm(after_pts - pts, axis=1).max()) if len(pts) else 0.0
            piece['max_move_mm'] = round(change * 1000, 1)
            if change < 0.0005:
                piece['status'] = 'already fits Venus'; drop_old(model, piece); continue
            if after['clipping_points'] > before['clipping_points']:
                piece['status'] = 'kept original (refit clipped more)'; drop_old(model, piece); continue
            if a.dry_run:
                piece['status'] = 'would refit'; continue
            dest = output / 'files' / '0009' / model
            with tempfile.TemporaryDirectory() as tmp:
                source_file = Path(tmp) / Path(model).name
                source_file.write_bytes(raw)
                staged = Path(tmp) / 'out' / Path(model).name
                try:
                    stats = build_one(source_file, staged, full)
                except Exception as ex:
                    piece['status'] = f'kept original (could not write a clean mesh: {ex})'; continue
                dest.parent.mkdir(parents=True, exist_ok=True)
                os.replace(staged, dest)
            piece['status'] = 'refit'; piece['output'] = str(dest)
            manifest[model] = {'part': part, 'settings': settings, 'made_for': piece['made_for'], 'from': origin,
                               'time': time.strftime('%Y-%m-%d %H:%M:%S')}
            manifest_changed = True
            piece['flips'] = stats['triangle_normal_flips']; piece['stabilised'] = stats['stabilized_triangle_updates']
            result['written'] += 1
    if result['written'] and not a.dry_run:
        output.mkdir(parents=True, exist_ok=True)
        (output / 'mod.json').write_text(json.dumps({'modinfo': {
            'title': OUTPUT_TITLE, 'version': '0.1.0', 'author': 'local',
            'description': 'Outfit pieces refit to Venus Body for Damiane on this computer by Hex Appeal. '
                           'Made from your installed files; not for redistribution. Load after the outfit mods.'}}, indent=2) + '\n',
            encoding='utf-8')
        records.mkdir(parents=True, exist_ok=True)
        history = json.loads(history_file.read_text(encoding='utf-8')) if history_file.is_file() else []
        history.append({**result, 'time': time.strftime('%Y-%m-%d %H:%M:%S')})
        history_file.write_text(json.dumps(history[-50:], indent=2) + '\n', encoding='utf-8')
    if manifest_changed and not a.dry_run:
        records.mkdir(parents=True, exist_ok=True)
        manifest_file.write_text(json.dumps(manifest, indent=2, sort_keys=True) + '\n', encoding='utf-8')
    result['removed'] = sum(1 for piece in result['pieces'] if piece.get('removed_old_refit'))
    result['seconds'] = round(time.time() - started, 1)
    text = json.dumps(result, indent=2)
    if a.result:
        a.result.parent.mkdir(parents=True, exist_ok=True)
        a.result.write_text(text + '\n', encoding='utf-8')
    lines = []
    output_entry = output.resolve().name
    enabled = any(Path(e).parts[0] == output_entry for e in src.order) or output_entry in src.active
    for piece in result['pieces']:
        line = f"{piece.get('model', piece['part'])}: {piece['status']}"
        if 'made_for' in piece: line += f"; made for {piece['made_for']}"
        if piece.get('before') and piece.get('after'):
            line += f"; clipping {piece['before']['clipping_points']} -> {piece['after']['clipping_points']}, gap {piece['before']['median_gap_mm']} -> {piece['after']['median_gap_mm']} mm, moved up to {piece['max_move_mm']} mm"
        print(line, flush=True)
        state = piece_state(piece['status'])
        if state == 'skipped': continue
        detail = ''
        if piece.get('before') and piece.get('after') and state in ('refit', 'needs', 'kept'):
            detail = (f"clipping {piece['before']['clipping_points']} -> {piece['after']['clipping_points']} points, "
                      f"moves up to {piece['max_move_mm']} mm")
        elif state in ('missing', 'error'):
            detail = piece['status']
        model = piece.get('model', '')
        installed = 'none'
        if model and (output / 'files' / '0009' / model).is_file(): installed = 'enabled' if enabled else 'disabled'
        made_for = pretty(piece.get('made_for', '')) if piece.get('made_for') not in (None, 'Venus') else piece.get('made_for', '')
        recorded = manifest.get(model, {}).get('settings')
        current = '' if installed == 'none' or recorded is None else ('1' if recorded == settings else '0')
        if piece.get('removed_old_refit'): detail = (detail + '; ' if detail else '') + 'old refit removed'
        fields = ['piece', piece['part'], Path(model).stem if model else '', state, made_for, pretty(piece.get('from', '')), detail, installed, current]
        lines.append('\t'.join(f.replace('\t', ' ') for f in fields))
    lines.append(f"done\t{result['written']}\t{output}\t{int(enabled)}\t{'check' if a.dry_run else 'refit'}\t{result['removed']}\t{len(manifest)}")
    print(f"Written {result['written']} piece(s) to {output} in {result['seconds']} s")
    if a.summary:
        a.summary.parent.mkdir(parents=True, exist_ok=True)
        a.summary.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
