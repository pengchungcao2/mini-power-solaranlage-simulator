"""Build the offline German radiation grid using Python 3, standard library only.

  python UE5/Tools/BuildLocalRadiation.py --output /outside/repo/Germany-2021-25.dwd CACHE [CACHE ...]

Input directories contain the original ZIPs, not extracted ASCII rasters. For
each YYYYMM in 202101..202512 and TYPE in global,diffuse download
https://opendata.dwd.de/climate_environment/CDC/grids_germany/monthly/radiation_TYPE/grids_germany_monthly_radiation_TYPE_YYYYMM.zip
plus the 83696-byte BETA2007.gsb (AdV, mirrored by OSGeo) from
https://raw.githubusercontent.com/OSGeo/proj-datumgrid/master/BETA2007.gsb

Redistribution credits:
DWD Climate Data Center (CDC), gridded monthly horizontal global and diffuse
radiation, Germany, V003, 2021–2025. CC BY 4.0, repacked at 0.01 kWh/m²;
missing and inconsistent cells removed, actual leap-month totals retained.
https://opendata.dwd.de/climate_environment/CDC/grids_germany/monthly/radiation_global/
https://opendata.dwd.de/climate_environment/CDC/grids_germany/monthly/radiation_diffuse/
https://opendata.dwd.de/climate_environment/CDC/Terms_of_use.pdf
https://creativecommons.org/licenses/by/4.0/
AdV BeTA2007 NTv2 geographic shifts (DHDN to ETRS89), converted to integer
microarcseconds. Free redistribution: https://cdn.proj.org/de_adv_README.txt

MPDWD001, little-endian. Header (32 bytes), BeTA2007 (84 × 62 pairs of
biased u32), north-first u32 raster of 1-based record numbers (zero = absent).
Each 244-byte record contains the original u32 raster index and sixty
chronological u16 GHI/DHI pairs. No timestamps, paths or machine-specific data.
"""
import argparse
from array import array
import hashlib
from pathlib import Path
import struct
import sys
import zipfile

WIDTH, HEIGHT = 654, 866
STRIDE = 244
BETA_SHA256 = "6588e7b5fcca7dfad848085b7b621bf4b2e73866a0af3c459daa955deaacc3da"


def source(dirs, name):
    for directory in dirs:
        path = directory / name
        if path.is_file():
            return path
    raise FileNotFoundError(name)


def datum_grid(dirs):
    raw = source(dirs, "BETA2007.gsb").read_bytes()
    if hashlib.sha256(raw).hexdigest() != BETA_SHA256:
        raise ValueError("Unexpected AdV BeTA2007 version or subgrid layout")
    grid = bytearray()
    for north, west, _, _ in struct.iter_unpack("<4f", raw[352:-16]):
        grid.extend(struct.pack("<II", 32000000 + round(1e6 * north), 32000000 + round(1e6 * west)))
    if len(grid) != 8 * 84 * 62:
        raise ValueError("Unexpected number of NTv2 nodes")
    return grid


def raster(dirs, kind, month):
    stem = f"grids_germany_monthly_radiation_{kind}_{month}"
    with zipfile.ZipFile(source(dirs, stem + ".zip")) as archive:
        raw = archive.read(stem + ".asc").replace(b"\r", b"")
    meta, sep, body = raw.partition(b"NODATA_VALUE -999\n")
    expected = (b"Datensatz_Version=V003", b"Werte_Dimension=kWh/m2", b"NCOLS 654",
                b"NROWS 866", b"XLLCORNER 3280500", b"YLLCORNER 5237500", b"CELLSIZE 1000")
    if not sep or not set(expected).issubset(meta.splitlines()):
        raise ValueError(f"{stem}: wrong grid, version or units")
    values = array("H")
    numbers = {b"-999": 0}
    for line in body.splitlines():
        parts = line.split()
        if len(parts) != WIDTH:
            raise ValueError(f"{stem}: wrong row width")
        for text in set(parts).difference(numbers):
            number = float(text)
            scaled = round(number * 100)
            if scaled < 0 or scaled > 35000 or abs(number * 100 - scaled) > 1e-6:
                raise ValueError(f"{stem}: unexpected irradiance {text!r}")
            numbers[text] = scaled
        values.extend(map(numbers.__getitem__, parts))
    if len(values) != WIDTH * HEIGHT:
        raise ValueError(f"{stem}: wrong row count")
    return values


def little(values):
    if sys.byteorder == "big":
        values.byteswap()
    return values.tobytes()


def build(dirs, output):
    shifts = datum_grid(dirs)
    if array('I').itemsize != 4 or array('H').itemsize != 2:
        raise RuntimeError("Requires 16-bit unsigned short and 32-bit unsigned int")
    indices = None
    invalid = set()
    for step in range(60):
        year, month = divmod(step, 12)
        ym = f"{2021 + year}{month + 1:02}"
        g = raster(dirs, "global", ym)
        d = raster(dirs, "diffuse", ym)
        if indices is None:
            indices = array("I", (i for i, v in enumerate(g) if v))
            records = bytearray(STRIDE * len(indices))
            ids = little(indices[:])
            for i in range(4):
                records[i::STRIDE] = ids[i::4]
        invalid.update(i for i in indices if not 0 < d[i] <= g[i])
        for offset, field in ((4, g), (6, d)):
            data = little(array("H", map(field.__getitem__, indices)))
            pos = offset + step * 4
            records[pos::STRIDE] = data[0::2]
            records[pos+1::STRIDE] = data[1::2]
        if month == 11:
            print(ym, len(indices) - len(invalid), "complete cells so far", flush=True)

    index = array("I", [0]) * (WIDTH * HEIGHT)
    count = 0
    for cell in indices:
        if cell not in invalid:
            count += 1
            index[cell] = count
    if not count:
        raise ValueError("No complete grid cells")
    header = struct.pack("<8s6I", b"MPDWD001", WIDTH, HEIGHT, 2021, 5, STRIDE, count)
    tmp = output.with_suffix(output.suffix + ".tmp")
    with tmp.open("wb") as target:
        target.write(header)
        target.write(shifts)
        target.write(little(index))
        # Skip any record with at least one unavailable/inconsistent month.
        start = 0
        for slot, cell in enumerate(indices):
            if cell in invalid:
                target.write(memoryview(records)[start:slot*STRIDE])
                start = (slot+1)*STRIDE
        target.write(memoryview(records)[start:])
    tmp.replace(output)
    print(output.name, output.stat().st_size, "bytes,", count, "complete cells,", len(invalid), "excluded")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Build local DWD radiation data")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("cache", type=Path, nargs="+")
    args = parser.parse_args()
    build(args.cache, args.output)
