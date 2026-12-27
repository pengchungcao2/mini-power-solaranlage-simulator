"""Reproduce the 46 x 37 European calendar using NASA POWER regional daily data.

Run python tools/weather-region.py to download missing responses and generate
tmp/r37-weather/region/{sites,normal,quality}.json. Pass --offline for local data only.
https://power.larc.nasa.gov/docs/services/api/temporal/daily/
"""

import argparse
import gzip
import json
import time
import urllib.error
import urllib.request
from datetime import date, timedelta
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "tmp/r37-weather/region"
API = "https://power.larc.nasa.gov/api/temporal/daily/regional"
YEARS = range(2021, 2026)
FIELDS = {
    "ALLSKY_SFC_SW_DWN": ("kW-hr/m^2/day", 1000, 0, 15),
    "ALLSKY_SFC_SW_DIFF": ("kW-hr/m^2/day", 1000, 0, 15),
    "T2M": ("C", 10, -80, 65),
    "PRECTOTCORR": ("mm/day", 10, 0, 1000),
}
GHI, DHI, TEMP, RAIN = FIELDS
# An extreme value present in the original MERRA-2 PRECTOTCORR response.
# Keep this single sample and flag it in the report, without widening the bounds.
RAIN_OUTLIER = (Decimal("9.375"), Decimal("38.5"), "20250725", Decimal("1086.61"))


def tiles():
    # One parameter, at most 10 x 10 degrees and 366 days per regional request.
    for north in (71, 61, 51, 41):
        for west in range(-11, 35, 10):
            yield west, min(35, west + 10), max(34, north - 10), north


def requests():
    for tile in tiles():
        for year in YEARS:
            for key in FIELDS:
                yield tile, year, key


def location(tile, year, key):
    west, east, south, north = tile
    return CACHE / f"{key}_{west}_{east}_{south}_{north}_{year}1231.json"


def save(path, raw):
    part = path.with_suffix(".part")
    part.write_bytes(raw)
    part.replace(path)


def check_header(doc, year, key):
    header = doc["header"]
    if (header["start"], header["end"], header["time_standard"]) != (f"{year}0101", f"{year}1231", "LST"):
        raise ValueError(f"{year} {key}: unexpected date range or time standard")
    if doc["messages"] or doc["parameters"][key]["units"] != FIELDS[key][0] or not doc["features"]:
        raise ValueError(f"{year} {key}: unexpected response: {doc['messages']}")


def download():
    CACHE.mkdir(parents=True, exist_ok=True)
    jobs = list(requests())
    earliest = 0
    errors = []
    for n, (tile, year, key) in enumerate(jobs, 1):
        path = location(tile, year, key)
        if path.exists():
            continue
        west, east, south, north = tile
        url = (f"{API}?latitude-min={south}&latitude-max={north}&longitude-min={west}"
               f"&longitude-max={east}&parameters={key}&community=RE"
               f"&start={year}0101&end={year}1231&format=JSON")
        for attempt in range(4):
            # One request at a time, at least 1.3 seconds between request starts.
            time.sleep(max(0, earliest - time.monotonic()))
            start = time.monotonic()
            earliest = start + 1.3
            try:
                request = urllib.request.Request(url, headers={"Accept-Encoding": "gzip"})
                with urllib.request.urlopen(request, timeout=60) as response:
                    raw = response.read()
                    if response.headers.get("Content-Encoding") == "gzip":
                        raw = gzip.decompress(raw)
                check_header(json.loads(raw), year, key)
                save(path, raw)
                print(f"{n}/{len(jobs)} {path.name} {time.monotonic()-start:.2f}s", flush=True)
                break
            except (OSError, ValueError) as err:
                wait = 5 * (2 ** attempt)
                if isinstance(err, urllib.error.HTTPError):
                    if err.code not in (408, 429, 500, 502, 503, 504):
                        raise
                    wait = max(wait, int(err.headers.get("Retry-After", 0)))
                print(f"{path.name}: {err}, waiting {wait}s", flush=True)
                earliest = time.monotonic() + wait
        else:
            errors.append(path.name)
    if errors:
        raise RuntimeError(f"Missing files, rerun to resume: {errors}")


def sites():
    # One point per native SYN1DEG cell in [-11,35] x [34,71], from the northwest.
    return [{"id": f"eu{row * 46 + col + 1:04d}", "lat": 70.5 - row, "lon": -10.5 + col}
            for row in range(37) for col in range(46)]


def source_cell(site, key):
    # Use integer millidegrees. Solar and weather layers have different native grids.
    x, y = round(site["lon"] * 1000), round(site["lat"] * 1000)
    if key in (GHI, DHI):  # SYN1DEG centers match the requested points exactly.
        return x, y
    return (x + 312) // 625 * 625, (y + 250) // 500 * 500  # MERRA-2


def targets(points, key, tile):
    west, east, south, north = tile
    result = {}
    for i, site in enumerate(points):
        x, y = source_cell(site, key)
        # A boundary cell may occur in adjacent NASA responses. Use it exactly once.
        if west * 1000 <= x < east * 1000 and south * 1000 <= y < north * 1000:
            if (x, y) in result:
                raise ValueError(f"{key}: duplicate assignment to {x},{y}")
            result[x, y] = i
    return result


def unique_keys(pairs):
    data = dict(pairs)
    if len(data) != len(pairs):
        raise ValueError("duplicate key in NASA response")
    return data


def dates(year):
    start = date(year, 1, 1)
    return [(start + timedelta(days=i)).strftime("%Y%m%d")
            for i in range((date(year + 1, 1, 1) - start).days)]


def read_tile(tile, year, key, wanted, days):
    path = location(tile, year, key)
    data = json.loads(path.read_bytes(), parse_float=Decimal, parse_int=Decimal,
                      object_pairs_hook=unique_keys)
    check_header(data, year, key)
    fill = data["header"]["fill_value"]
    _, _, low, high = FIELDS[key]
    samples = {}
    expected = set(days)
    for feature in data["features"]:
        lon, lat = feature["geometry"]["coordinates"][:2]
        point = wanted.get((lon * 1000, lat * 1000))
        if point is None:
            continue
        values = feature["properties"]["parameter"][key]
        if point in samples or values.keys() != expected:
            raise ValueError(f"{path.name} {lon},{lat}: duplicate point or incomplete dates")
        for day, v in values.items():
            if (not isinstance(v, Decimal) or not v.is_finite() or v == fill or
                    (not low <= v <= high and not (key == RAIN and (lon, lat, day, v) == RAIN_OUTLIER))):
                raise ValueError(f"{path.name} {lon},{lat} {day}: invalid {v}")
        samples[point] = [values[day] for day in days]
    if len(samples) != len(wanted):
        raise ValueError(f"{path.name}: missing cells for {set(wanted.values()) - set(samples)}")
    return samples


def compile_tile(tile, points, result, stats):
    selected = {key: targets(points, key, tile) for key in FIELDS}
    sums = {key: {i: [Decimal(0)] * 365 for i in selected[key].values()} for key in FIELDS}
    for year in YEARS:
        days = dates(year)
        # Check all days, including 2024-02-29, and omit only that day from the means.
        use = [i for i, day in enumerate(days) if not day.endswith("0229")]
        source = {}
        for key in FIELDS:
            samples = source[key] = read_tile(tile, year, key, selected[key], days)
            for point, values in samples.items():
                stats["raw_values"] += len(values)
                stats["raw_min"][key] = min(stats["raw_min"][key], float(min(values)))
                stats["raw_max"][key] = max(stats["raw_max"][key], float(max(values)))
                if key == RAIN:
                    for day, v in zip(days, values):
                        if v > 200:
                            stats["rain_above_200_mm"].append([points[point]["id"], day, float(v)])
                total = sums[key][point]
                for j, index in enumerate(use):
                    total[j] += values[index]
        for point, diffuse in source[DHI].items():
            for day, d, g in zip(days, diffuse, source[GHI][point]):
                if d > g:
                    stats["raw_diffuse_excess_days"] += 1
                    excess = float((d - g) * 1000)
                    if excess > stats["raw_diffuse_max_excess_wh"]:
                        stats["raw_diffuse_max_excess_wh"] = excess
                        stats["raw_diffuse_max_location"] = [points[point]["id"], day, float(d), float(g)]
    for k, (key, (_, scale, *_)) in enumerate(FIELDS.items()):
        for point, values in sums[key].items():
            for j, total in enumerate(values):
                if result[point][j][k] is not None:
                    raise ValueError(f"multiple tiles assigned to {points[point]['id']} {key}")
                mean = total * scale / len(YEARS)
                result[point][j][k] = int(mean.to_integral_value(rounding=ROUND_HALF_UP))


def generate():
    points = sites()
    result = [[[None] * 4 for _ in range(365)] for _ in points]
    stats = {"raw_values": 0, "raw_min": {k: 10000 for k in FIELDS}, "raw_max": {k: -10000 for k in FIELDS},
             "raw_diffuse_excess_days": 0, "raw_diffuse_max_excess_wh": 0, "rain_above_200_mm": [],
             "capped_days": 0, "capped_max_wh": 0, "capped_total_wh": 0, "capped_sites": 0}
    for tile in tiles():
        compile_tile(tile, points, result, stats)
        print(f"Checked {tile}", flush=True)
    if stats["raw_values"] != len(points) * sum(len(dates(year)) for year in YEARS) * len(FIELDS):
        raise ValueError("unexpected source value count")
    for i, rows in enumerate(result):
        stats["capped_sites"] += int(any(row[1] > row[0] for row in rows if None not in row))
        for row in rows:
            if None in row:
                raise ValueError(f"Incomplete calendar for {points[i]['id']}")
            # Diffuse values above global would imply negative direct radiation.
            # Bound only the rounded five-year diffuse mean, preserving the raw files.
            if row[1] > row[0]:
                excess = row[1] - row[0]
                stats["capped_days"] += 1
                stats["capped_max_wh"] = max(stats["capped_max_wh"], excess)
                stats["capped_total_wh"] += excess
                row[1] = row[0]
    return {"sites": points, "normal": result, "quality": stats}


def export(outputs, check):
    for name, value in outputs.items():
        path = CACHE / (name + ".json")
        content = (json.dumps(value, separators=(",", ":")) + "\n").encode("ascii")
        if check:
            if path.read_bytes() != content:
                raise ValueError(f"{path} differs from source data")
        else:
            save(path, content)
        print("Verified" if check else "Generated", path)
    print(outputs["quality"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--offline", action="store_true", help="never access the network")
    parser.add_argument("--check", action="store_true", help="compare cached output files")
    args = parser.parse_args()
    if not args.offline:
        download()
    export(generate(), args.check)
