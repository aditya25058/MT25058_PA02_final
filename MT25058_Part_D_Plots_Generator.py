import csv
import sys

def generate_plots_code(csv_file):
    data = []
    try:
        with open(csv_file, 'r') as f:
            reader = csv.DictReader(f)
            for row in reader:
                data.append(row)
    except FileNotFoundError:
        print(f"Error: {csv_file} not found. Using dummy data for generation.")
        data = []

    # Organize data
    # We need to structure it so we can print it as Python lists
    # Structure: impl -> size -> threads -> metrics
    
    # We need to extract unique sizes, threads, impls manually to sort them
    sizes = sorted(list(set([int(r['MessageSize']) for r in data]))) if data else [1024, 16384, 65536, 524288]
    threads = sorted(list(set([int(r['Threads']) for r in data]))) if data else [1, 2, 4, 8]
    impls = sorted(list(set([r['Implementation'] for r in data]))) if data else ["A1", "A2", "A3"]

    code = f"""import matplotlib.pyplot as plt
import numpy as np

# Hardcoded Data Generated from {csv_file}
# Roll Number: MT25058

sizes = {sizes}
threads = {threads}
impls = {impls}

"""
    
    # Helper to filter data
    def get_val(impl, size, thread, metric):
        for r in data:
            if r['Implementation'] == impl and int(r['MessageSize']) == size and int(r['Threads']) == thread:
                v = r[metric]
                try:
                    return float(v)
                except (ValueError, TypeError):
                    return 0.0
        return 0.0

    # 1. Throughput vs Message Size (Fix Threads=Max or Average? Usually threads=1 or max. Let's pick Max Threads)
    # The prompt says "Plot throughput vs message size". It doesn't specify fixed threads.
    # Usually we show one line per Implementation, at a fixed thread count (e.g. 1 or 8).
    # Let's verify what's best. Usually max threads shows bandwidth saturation.
    # I will pick the largest thread count found.
    fixed_thread = threads[-1]
    
    code += f"# Data for Throughput vs Message Size (at Threads={fixed_thread})\n"
    for impl in impls:
        vals = [get_val(impl, s, fixed_thread, 'Throughput_Gbps') for s in sizes]
        code += f"throughput_{impl} = {vals}\n"
    
    # 2. Latency vs Thread Count (Fix Message Size=?)
    # Usually small message size (1KB) is interesting for latency, or large.
    # Let's pick 1KB.
    fixed_size = sizes[0]
    code += f"\n# Data for Latency vs Thread Count (at MessageSize={fixed_size})\n"
    for impl in impls:
        vals = [get_val(impl, fixed_size, t, 'Latency_us') for t in threads]
        code += f"latency_{impl} = {vals}\n"

    # 3. Cache Misses (LLC) vs Message Size (Fix Threads=1 or Max? Cache contention depends on threads.)
    # Let's use Threads=1 to see pure cache behavior per flow, OR Threads=Max to see contention.
    # "Which cache level shows the most reduction... How does thread count interact...".
    # Keep it simple: Fixed Threads = 1 for cache misses vs size.
    fixed_thread_cache = 1
    code += f"\n# Data for LLC Misses vs Message Size (at Threads={fixed_thread_cache})\n"
    for impl in impls:
        vals = [get_val(impl, s, fixed_thread_cache, 'LLC_misses') for s in sizes]
        code += f"llc_misses_{impl} = {vals}\n"

    # 4. CPU Cycles per Byte (Fix Threads=1?)
    # Cycles per Byte = Cycles / (Throughput_Gbps * 1e9 / 8 * Duration)? No.
    # We measured Cycles for the WHOLE duration. 
    # Bytes Sent = Throughput * Duration (approx) or we can use the BytesSent returned if we had it.
    # In the CSV we only have Throughput. 
    # Total Bytes = Throughput_Gbps * 1e9 / 8 * Duration.
    # Cycles per Byte = Cycles / Total Bytes.
    # Duration is fixed (5).
    duration = 5.0
    code += f"\n# Data for CPU Cycles/Byte vs Message Size (at Threads={fixed_thread})\n"
    for impl in impls:
        # Calculate derived metric
        derived_vals = []
        for s in sizes:
            cyc = get_val(impl, s, fixed_thread, 'Cycles')
            thpt = get_val(impl, s, fixed_thread, 'Throughput_Gbps')
            total_bytes = thpt * 1e9 / 8.0 * duration
            if total_bytes > 0:
                derived_vals.append(cyc / total_bytes)
            else:
                derived_vals.append(0.0)
        code += f"cycles_byte_{impl} = {derived_vals}\n"

    code += """
# Plotting

# 1. Throughput vs Message Size
plt.figure()
for impl in impls:
    plt.plot(sizes, eval(f"throughput_{impl}"), marker='o', label=impl)
plt.xlabel('Message Size (Bytes)')
plt.ylabel('Throughput (Gbps)')
plt.title(f'Throughput vs Message Size (Threads={threads[-1]})')
plt.legend()
plt.grid(True)
plt.savefig('throughput_vs_size.png')
# plt.show()

# 2. Latency vs Thread Count
plt.figure()
for impl in impls:
    plt.plot(threads, eval(f"latency_{impl}"), marker='o', label=impl)
plt.xlabel('Thread Count')
plt.ylabel('Latency (us)')
plt.title(f'Latency vs Thread Count (Size={sizes[0]})')
plt.legend()
plt.grid(True)
plt.savefig('latency_vs_threads.png')

# 3. LLC Misses vs Message Size
plt.figure()
for impl in impls:
    plt.plot(sizes, eval(f"llc_misses_{impl}"), marker='o', label=impl)
plt.xlabel('Message Size (Bytes)')
plt.ylabel('LLC Misses')
plt.title(f'LLC Misses vs Message Size (Threads={1})')
plt.legend()
plt.grid(True)
plt.savefig('llc_misses_vs_size.png')

# 4. Cycles per Byte vs Message Size
plt.figure()
for impl in impls:
    plt.plot(sizes, eval(f"cycles_byte_{impl}"), marker='o', label=impl)
plt.xlabel('Message Size (Bytes)')
plt.ylabel('CPU Cycles per Byte')
plt.title(f'CPU Cycles per Byte vs Message Size (Threads={threads[-1]})')
plt.legend()
plt.grid(True)
plt.savefig('cycles_per_byte.png')

print("Plots generated successfully: throughput_vs_size.png, latency_vs_threads.png, llc_misses_vs_size.png, cycles_per_byte.png")
"""

    with open("MT25058_Part_D_Plots.py", "w") as f:
        f.write(code)
    print("Generated MT25058_Part_D_Plots.py with hardcoded values.")

if __name__ == "__main__":
    generate_plots_code("MT25058_PA02_Results.csv")
