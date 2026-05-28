import os
import json
from dataclasses import dataclass
import matplotlib.pyplot as plt

@dataclass
class SampleGroup:
    x: list[int]
    y: list[float]

def main():
    groups: dict[SampleGroup] = {}
    with os.scandir("data/") as entries:
        for entry in entries:
            if entry.is_file():
                with open(entry, "r") as f:
                    sample = json.load(f)
                    model = sample["arguments"]["concurrency_model"]
                    if model not in groups.keys():
                        groups[model] = SampleGroup([],[])
                    groups[model].x.append(sample["arguments"]["concurrency"])
                    # groups[model].requests_per_second.append(sample["results"]["requests_per_second"])
                    groups[model].y.append(sample["results"]["megabits_per_second"])

    plt.figure(figsize=(5, 2.7), layout='constrained')
    for key, value in groups.items():
        plt.scatter(value.x, value.y, label=key)
    plt.xlabel('Concurrency')
    plt.ylabel('Mbps')
    plt.title("Concurrent Linux Server Performance")
    plt.legend()
    plt.show()

if __name__ == "__main__":
    main()