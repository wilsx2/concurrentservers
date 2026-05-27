#!/usr/bin/env python3
import asyncio
import argparse
import os
import sys
import subprocess


def calc_mbps(total_bytes: int, duration_seconds: float) -> float:
    return (total_bytes * 8) / 1_000_000 / duration_seconds


async def worker(
    chunk_size: int,
    stop_event: asyncio.Event,
):
    payload = os.urandom(chunk_size)

    sent = 0
    received = 0

    reader, writer = await asyncio.wait_for(
        asyncio.open_connection("127.0.0.1", 5555), timeout=5.0
    )
    while not stop_event.is_set():
        writer.write(payload)
        await writer.drain()

        data = await asyncio.wait_for(
            reader.read(chunk_size),
            timeout=5.0,
        )

        sent += len(payload)
        received += len(data)

    writer.close()
    await writer.wait_closed()

    return sent, received


async def load_test(
    connections: int, duration: float, chunk_size: int
) -> tuple[int, int]:
    stop_event = asyncio.Event()
    workers = [
        asyncio.create_task(worker(chunk_size, stop_event)) for _ in range(connections)
    ]
    print("Starting")

    print("Running")
    start = asyncio.get_event_loop().time()
    deadline = start + duration

    while True:
        now = asyncio.get_event_loop().time()
        elapsed = now - start
        if elapsed >= duration:
            break
        pct = elapsed / duration * 100
        print(
            f"\r    {elapsed:.2f}/{duration}s ({pct:.0f}%)             ",
            end="",
            flush=True,
        )
        tick = duration / 100.0
        remaining = deadline - asyncio.get_event_loop().time()
        await asyncio.sleep(min(tick, remaining))
    print("\nComplete")
    stop_event.set()

    results = await asyncio.gather(*workers, return_exceptions=True)

    total_sent = 0
    total_received = 0

    for result in results:
        if isinstance(result, Exception):
            continue
        sent, received = result
        total_sent += sent
        total_received += received
    total_processed = total_sent + total_received

    avg_mbps_sent = calc_mbps(total_sent, duration)
    avg_mbps_received = calc_mbps(total_received, duration)
    avg_mbps_processed = calc_mbps(total_processed, duration)

    print(
        f"    Processed {avg_mbps_processed:.1f} Mbps\n"
        f"    (Sent {avg_mbps_sent:.1f} Mbps)\n"
        f"    (Received {avg_mbps_received:.1f} Mbps)"
    )
    return total_sent, total_received

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--connections",
        "-c",
        type=int,
        default=10,
        help="Number of concurrent connections (default: 10)",
    )
    parser.add_argument(
        "--duration",
        "-d",
        type=float,
        default=3.0,
        help="Test duration in seconds (default: 10)",
    )
    parser.add_argument(
        "--chunk-size", type=int, default=4096, help="Bytes per write (default: 4096)"
    )
    args = parser.parse_args()

    try:
        asyncio.run(
            load_test(args.connections, args.duration, args.chunk_size)
        )
    except KeyboardInterrupt:
        sys.exit(0)


if __name__ == "__main__":
    main()
