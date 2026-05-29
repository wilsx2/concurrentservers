import sys
import os
import json
import argparse
from dataclasses import dataclass
import matplotlib.pyplot as plt
import numpy as np

@dataclass
class SampleGroup:
    x: np.array[int]
    y: np.array[float]

def get_group(name: str) -> SampleGroup:
    group = SampleGroup([],[])
    try:
        with os.scandir("data/"+name) as entries:
            for entry in entries:
                if entry.is_file():
                    with open(entry, "r") as f:
                        sample = json.load(f)
                        group.x = np.append(group.x, sample["arguments"]["concurrency"])
                        group.y = np.append(group.y, sample["results"]["megabits_per_second"])
    except:
        group = None
    return group

def make_plot(group_names: list[str]):
    plt.figure(figsize=(5, 2.7), layout='constrained')

    for name in group_names:
        group = get_group(name)
        if group:
            plt.scatter(group.x, group.y, label=name)
            
        else:
            print(f"Data could not be found for '{name}'")
    
    plt.xlabel('Concurrency')
    plt.ylabel('Mbps')
    # plt.xscale('log')
    plt.title("Concurrent Linux Server Performance")
    plt.legend()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--servers", "-s",
        type=str,
        default="sequential,forking,preforking,threaded,prethreaded",
        help="Comma seperated list of servers to plot and compare"
    )
    # parser.add_argument(
    #     "--metric", "-m",
    #     type=str,
    #     default="sequential,forking,preforking,threaded,prethreaded",
    #     help="Performance metric (mbps or rps)"
    # )
    args = parser.parse_args()

    make_plot(args.servers.split(','))
    try:
        plt.show()
    except KeyboardInterrupt:
        sys.exit(0)
    

if __name__ == "__main__":
    main()