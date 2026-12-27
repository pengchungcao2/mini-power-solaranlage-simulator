"""Build the 2021–2025 mean calendar from NASA POWER Daily (Python 3.10+).

Run python tools/weather-normal.py to download missing responses and generate.
Use --offline --check to reproduce the comparison using only cached responses.
Each daily row is [GHI Wh/m², DHI Wh/m², mean °C × 10, precipitation mm × 10].
Each date is a mean of five local solar days, not a local civil time measurement.
Source: https://power.larc.nasa.gov/docs/services/api/temporal/daily/
"""

import argparse
import json
import re
import time
import urllib.request
from datetime import date, timedelta
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "tmp/r37-weather/2021-2025"
SITES = ROOT / "src/weather-sites.json"
WEB = ROOT / "src/weather-normal.json"
NATIVE = ROOT / "UE5/Source/Solarwerk/SolarCalendar.h"
START, STOP = date(2021, 1, 1), date(2026, 1, 1)
DAYS = [(START + timedelta(days=n)).strftime("%Y%m%d") for n in range((STOP - START).days)]
# Key by calendar month and day so March doesn't shift in leap years.
GROUPS = [[f"{year}{day[4:]}" for year in range(START.year, STOP.year)]
          for day in DAYS if day.startswith(str(START.year))]
# API units, integer multiplier and loose bounds to catch corrupt data or unit changes.
FIELDS = {
    "ALLSKY_SFC_SW_DWN": ("kW-hr/m^2/day", 1000, 0, 15),
    "ALLSKY_SFC_SW_DIFF": ("kW-hr/m^2/day", 1000, 0, 15),
    "T2M": ("C", 10, -80, 65),
    "PRECTOTCORR": ("mm/day", 10, 0, 1000),
}


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate key: {key}")
        result[key] = value
    return result


def validate(raw, site):
    data = json.loads(raw, parse_float=Decimal, parse_int=Decimal, object_pairs_hook=unique_keys)
    header = data["header"]
    if (header["start"], header["end"], header["time_standard"]) != (DAYS[0], DAYS[-1], "LST"):
        raise ValueError("unexpected date range or time standard")
    if data["messages"]:
        raise ValueError(data["messages"])
    # NASA returns the requested point rounded to three decimal places.
    lon, lat = data["geometry"]["coordinates"][:2]
    if max(abs(lon - site["lon"]), abs(lat - site["lat"])) > Decimal("0.00051"):
        raise ValueError("coordinates differ from site list")
    values = data["properties"]["parameter"]
    for key, (unit, *_) in FIELDS.items():
        if data["parameters"][key]["units"] != unit or values[key].keys() != set(DAYS):
            raise ValueError(f"{key}: wrong unit or missing/extra dates")
    for day in DAYS:
        for key, (_, _, low, high) in FIELDS.items():
            v = values[key][day]
            if (not isinstance(v, Decimal) or not v.is_finite()
                    or v == header["fill_value"] or not low <= v <= high):
                raise ValueError(f"{day}: invalid {key} value {v}")
        if values["ALLSKY_SFC_SW_DIFF"][day] > values["ALLSKY_SFC_SW_DWN"][day]:
            raise ValueError(f"{day}: diffuse irradiation exceeds global irradiation")
        rain = values["PRECTOTCORR"][day]
        if rain > 200:
            print(f"Review unusually high NASA rainfall: {site['id']} {day} {rain} mm (kept as received)")
    # Validate leap day above, omit it from the calendar. Round once after averaging.
    rows = []
    for group in GROUPS:
        row = []
        for key, (_, scale, *_) in FIELDS.items():
            mean = sum(values[key][day] for day in group) / len(group)
            row.append(int((mean * scale).to_integral_value(rounding=ROUND_HALF_UP)))
        rows.append(row)
    return rows


def write_file(path, content):
    tmp = path.with_suffix(path.suffix + ".part")
    tmp.write_bytes(content)
    tmp.replace(path)


def load(site, args):
    path = CACHE / (site["id"] + ".json")
    if args.offline or (path.exists() and not args.refresh):
        return validate(path.read_bytes(), site)
    url = ("https://power.larc.nasa.gov/api/temporal/daily/point?parameters="
           + ",".join(FIELDS) + f"&community=RE&longitude={site['lon']}&latitude={site['lat']}"
           + f"&start={DAYS[0]}&end={DAYS[-1]}&format=JSON")
    for delay in (1.3, 5, 15):
        time.sleep(delay)  # Sequential requests only, including retries.
        try:
            with urllib.request.urlopen(url, timeout=30) as response:
                raw = response.read()
            break
        except OSError:
            if delay == 15:
                raise
    rows = validate(raw, site)
    path.parent.mkdir(parents=True, exist_ok=True)
    write_file(path, raw)
    return rows


def render(cities, left, right):
    sections = []
    for days in cities:
        rows = [left + ",".join(map(str, row)) + right for row in days]
        lines = [",".join(rows[i:i + 10]) for i in range(0, len(rows), 10)]
        sections.append("  " + left + "\n    " + ",\n    ".join(lines) + "\n  " + right)
    return left + "\n" + ",\n".join(sections) + "\n" + right


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--offline", action="store_true", help="never access the network")
    source.add_argument("--refresh", action="store_true", help="replace cached responses from NASA")
    parser.add_argument("--check", action="store_true", help="compare generated data without replacing it")
    args = parser.parse_args()
    manifest = SITES.read_bytes()
    sites = json.loads(manifest, parse_float=Decimal, object_pairs_hook=unique_keys)
    if (not sites or len({site["id"].lower() for site in sites}) != len(sites)
            or any(not re.fullmatch(r"[a-zA-Z0-9_-]+", site["id"]) for site in sites)):
        raise ValueError("expected unique site IDs")
    cities = []
    for site in sites[:27]:
        print(f"{len(cities) + 1:02d}/{len(sites)} {site['id']}", flush=True)
        if not (-90 <= site["lat"] <= 90 and -180 <= site["lon"] <= 180):
            raise ValueError(f"invalid site coordinates for {site['id']}")
        cities.append(load(site, args))
    if len(sites) > 27:
        region = CACHE.parent / "region"
        bounds = json.loads((region / "sites.json").read_bytes(), parse_float=Decimal)
        grid = json.loads((region / "normal.json").read_bytes())
        if len(grid) != 1702 or len(sites) != 1738 or len(bounds) != len(grid):
            raise ValueError("the European grid must have 46 columns and 37 rows")
        for i, (center, year) in enumerate(zip(bounds, grid)):
            site = sites[27 + i]
            if site["id"] != f"eu{i+1:04d}" or any(center[key] != site[key] for key in ("id", "lat", "lon")):
                raise ValueError(f"mismatched grid point {i}")
            if len(year) != 365 or any(len(row)!=4 or not all(type(v) is int for v in row)
                    or not 0 <= row[1] <= row[0] <= 15000 or not -900 <= row[2] <= 700
                    or not 0 <= row[3] < 20000 for row in year):
                raise ValueError(f"invalid record in {site['id']}")
            cities.append(year)
        for site in sites[1729:]:
            cities.append(load(site, args))
    for index, key in enumerate(FIELDS):
        column = [row[index] for days in cities for row in days]
        print(f"{key} x {FIELDS[key][1]}: {len(column)} days, min {min(column)}, max {max(column)}")
    outputs = {
        WEB: render(cities, "[", "]") + "\n",
        NATIVE: ("#pragma once\nnamespace solar::weather\n{\n"
                 + "#if defined(UE_BUILD_DEVELOPMENT) && !defined(SOLAR_CALENDAR_DATA)\n"
                 + f"extern const int daily[{len(cities)}][365][4];\n#else\n"
                 + "#ifdef SOLAR_CALENDAR_DATA\nextern const\n#else\ninline constexpr\n#endif\n"
                 + f"int daily[{len(cities)}][365][4]="
                 + render(cities, "{", "}") + ";\n#endif\n}\n"),
    }
    if SITES.read_bytes() != manifest:
        raise ValueError("site list changed during generation; rerun to sync the calendar")
    for path, text in outputs.items():
        if args.check:
            if path.read_text(encoding="utf-8") != text:
                raise ValueError(f"{path} differs from source data")
            print("Verified", path.name)
        else:
            write_file(path, text.encode("ascii"))
            print("Generated", path.name)


if __name__ == "__main__":
    main()
