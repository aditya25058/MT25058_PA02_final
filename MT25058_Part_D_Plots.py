import matplotlib.pyplot as plt
import numpy as np

# Hardcoded Data Generated from MT25058_PA02_Results.csv
# Roll Number: MT25058

sizes = [1024, 16384, 65536, 524288]
threads = [1, 2, 4, 8]
impls = ['A1', 'A2', 'A3']

# Data for Throughput vs Message Size (at Threads=8)
throughput_A1 = [27.3041, 95.2027, 74.9312, 19.0438]
throughput_A2 = [21.2731, 100.3868, 93.0433, 30.9699]
throughput_A3 = [5.3825, 60.5464, 87.5557, 35.0258]

# Data for Latency vs Thread Count (at MessageSize=1024)
latency_A1 = [2.3075, 1.0422, 0.5271, 0.3]
latency_A2 = [2.0468, 1.0579, 0.6261, 0.3851]
latency_A3 = [8.8376, 4.3592, 2.3534, 1.522]

# Data for LLC Misses vs Message Size (at Threads=1)
llc_misses_A1 = [24158543.0, 99948506.0, 124136491.0, 190707554.0]
llc_misses_A2 = [24515864.0, 108364576.0, 131831305.0, 240479825.0]
llc_misses_A3 = [48789347.0, 88670332.0, 156970272.0, 254242129.0]

# Data for CPU Cycles/Byte vs Message Size (at Threads=8)
cycles_byte_A1 = [7.563567740639684, 1.5095285474214493, 1.2806008772420567, 7.7483284829288275]
cycles_byte_A2 = [7.117853768750206, 1.3594545639068085, 1.0471853475360398, 6.403058566052845]
cycles_byte_A3 = [24.342768838866697, 2.1129712526987565, 1.4780240977937473, 6.235778606764157]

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
