# Data

| Folder / file | What it is | Source |
| --- | --- | --- |
| `sample_vehicle.log` | Small hand-written demo log with real SAE J2012 OBD-II codes (P0133, C0035, P0128, P0420, P0300). Line 15 is invalid on purpose. | Written for this project |
| `real/obd_14cars_sample.log` | Every 20th usable row of a real OBD-II dataset (14 cars), converted to the analyzer's log format: 2,390 lines. | Kaggle dataset below |
| `raw/` (not in Git) | Place for the original CSV on your own computer. Ignored by `.gitignore`. | Download it yourself |

## Real dataset

- **Name:** OBD-II datasets (file `exp1_14drivers_14cars_dailyRoutes.csv`)
- **Author:** Cephas Barreto, Master's research at UFRN, Brazil
- **Link:** https://www.kaggle.com/datasets/cephasax/obdii-ds3
- **License:** CC0: Public Domain
- **Content:** OBD-II readings from 14 cars on daily routes, recorded with an ELM327 adapter (60,439 CSV rows, 2017).

The raw CSV (7 MB) is not committed. The converter and the link make the sample reproducible.

## How the CSV is converted

| CSV row | Log line |
| --- | --- |
| `TROUBLE_CODES` contains codes | One `ERROR` line per code: `DTC P0133` |
| `DTC_NUMBER` starts with `MIL is ON` | `WARN Malfunction indicator lamp (MIL) is on` |
| Otherwise | `INFO OBD snapshot speed=… km/h rpm=… coolant=… C` |
| No timestamp (empty row) | Skipped and counted |

The component is the vehicle id (`car1` … `car14`). Epoch-millisecond timestamps become UTC.
Lines are sorted by time.

Things found in the real data:

- 12,925 of 60,439 rows are completely empty; they are skipped.
- Some cells hold several codes without a separator, e.g. `P0079P2004P3000`; they are split.
- Some rows list trouble codes while `DTC_NUMBER` says "0 codes"; the codes are kept as reported.
- Codes are kept as codes. Their meaning can be looked up in the SAE J2012 list; manufacturer
  codes such as `P3000` or `U1004` may not be standard.

## Regenerate

```bash
mkdir -p data/raw
# copy exp1_14drivers_14cars_dailyRoutes.csv into data/raw/
python3 tools/convert_obd_dataset.py data/raw/exp1_14drivers_14cars_dailyRoutes.csv data/real/obd_14cars_sample.log --every 20
python3 tools/convert_obd_dataset.py data/raw/exp1_14drivers_14cars_dailyRoutes.csv /tmp/obd_full.log   # all 47,878 lines
./build/diagnostic_analyzer data/real/obd_14cars_sample.log
```
