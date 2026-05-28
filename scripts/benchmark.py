#!/usr/bin/env python3
import socket
import argparse
import os
import sys
import subprocess
import time
import json
from datetime import datetime
from serverserver import PORT

def request_server(host: str, name: str) -> None:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as client_socket:
        client_socket.connect((host, PORT))
        client_socket.sendall(name.encode())
        response = client_socket.recv(1024).decode()
    if response != "SUCCESS":
        raise Exception("Received error from server-server: " + response)

def benchmark_single(
    host: str, name: str, concurrency: int, duration: int, threads: int
) -> None:
    print(f"{name}:{concurrency}")
    
    # Load test
    args = ["wrk", f"-t{threads}", f"-c{concurrency}", f"-d{duration}s", f"-s./scripts/report.lua", f"http://{host}:8080/"]
    print(" ".join(args))
    subprocess.run(args, stdout=subprocess.DEVNULL)

    # Modify and save report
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
        os.makedirs(f"data/{name}/", exist_ok= True)
        with open(f"data/{name}/{datetime_string}.json", "w") as final:
            json.dump(report, final)
    os.remove("./data/temp")

def benchmark_batch(
    host: str, names: list[str], concurrencies: list[str], duration: int, threads: int
) -> bool:
    for name in names:
        try: 
            request_server(host, name)
            time.sleep(0.25)
        except Exception as e:
            print(f"Request for '{name}' failed: {e}")
            continue

        for concurrency in concurrencies:
            try:
                benchmark_single(host, name, concurrency, duration, threads)
            except Exception as e:
                print(f"Exception occured with {name} @ c={concurrency}: {e}")
                continue

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--host", "-o",
        type=str,
        default="127.0.0.1",
        help="Host running the 'serverserver.py' script"
    )
    parser.add_argument(
        "--servers", "-s",
        type=str,
        default="sequential,forking,preforking,threaded,prethreaded",
        help="Comma seperated list of servers to request and benchmark"
    )
    parser.add_argument(
        "--concurrencies", "-c",
        type=str,
        default="16,32,64,128,256,512,1028,2056",
        help="Comma separated list of concurrent connections to run (default: 16,32,64,128,256,512,1028,2056)",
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
        default=5,
        help="Number of times to run (default: 1)"
    )
    args = parser.parse_args()

    try:
        for _ in range(args.repeat):
            benchmark_batch(
                args.host,
                args.servers.split(","),
                list(map(int,args.concurrencies.split(","))),
                args.duration,
                args.threads    
            )
    except KeyboardInterrupt:
        sys.exit(0)


if __name__ == "__main__":
    main()
