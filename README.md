# Advent of Code 2026

## How to Download Inputs

- Login with your GitHub account on https://adventofcode.com
- Go to **Develop** mode and get the **session** token under **Storage**
- Export the session token:

```sh
export AOC_SESSION="<session_cookie>"
```

- Download the target input by using **curl**:

```sh
curl -sS --fail \
  -H "Cookie: session=${AOC_SESSION}" \
  "https://adventofcode.com/2026/day/<day>/input" \
  -o <day>.txt
```

## How to Compile the Code

```sh
make -f playground/makefile run target=<target_dir>
```
