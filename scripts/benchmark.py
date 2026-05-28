#!/usr/bin/env python3
import argparse
import os
import sys
import subprocess
import time
import json
from datetime import datetime

def benchmark_single(
    name: str, concurrency: int, duration: int, threads: int
) -> None:
    # Run server and load test it
    server = subprocess.Popen("./build/" + name)
    time.sleep(0.25)
    args = ["wrk", f"-t{threads}", f"-c{concurrency}", f"-d{duration}s", f"-s./scripts/report.lua", f"http://127.0.0.1:8080/"]
    print(" ".join(args))
    subprocess.run(args)
    time.sleep(0.25)
    server.terminate()

    # Modify report
    with open("data/temp", "r") as temp:
        report = json.load(temp)
        if sum(dict(report["results"]["errors"]).values()):
            raise Exception(f"wrk reported network errors: " + str(report["errors"]))
        report["arguments"] = {
            "concurrency_model": name,
            "threads": threads,
            "concurrency": concurrency,
            "duration": duration
        }

        datetime_string = datetime.now().strftime("%S:%M:%H:%d:%m:%Y")
        with open(f"data/{datetime_string}.json", "w") as final:
            json.dump(report, final)
    os.remove("./data/temp")

def benchmark_batch(
    names: list[str], concurrencies: list[str], duration: int, threads: int
) -> bool:
    for name in names:
        for concurrency in concurrencies:
            try:
                benchmark_single(name, concurrency, duration, threads)
            except Exception as e:
                print(f"Exception occured with {name} @ c={concurrency}: {e}")
                continue

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--servers", "-s",
        type=str,
        default="sequential forking preforking threaded prethreaded",
        help="Servers to run and benchmark"
    )
    parser.add_argument(
        "--concurrencies", "-c",
        type=str,
        default="5 25 150 250 1000 2500 5000 10000",
        help="Number of concurrent connections, may list multiple to run (default: 5 25 150 250 1000 2500 5000 10000)",
    )
    parser.add_argument(
        "--duration", "-d",
        type=int,
        default=10,
        help="Test duration in seconds (default: 10)",
    )
    parser.add_argument(
        "--threads", "-t",
        type=int,
        default=8,
        help="Threads to run with wrk (default: 8)"
    )
    parser.add_argument(
        "--repeat", "-r",
        type=int,
        default=3,
        help="Number of times to run (default: 3)"
    )
    args = parser.parse_args()

    try:
        for _ in range(args.repeat):
            benchmark_batch(
                args.servers.split(" "),
                list(map(int,args.concurrencies.split(" "))),
                args.duration,
                args.threads    
            )
    except KeyboardInterrupt:
        sys.exit(0)


if __name__ == "__main__":
    main()
