#!/bin/bash

# MT25058 Part C Experiment Script

RESULTS_FILE="MT25058_PA02_Results.csv"
DURATION=5
PORT_BASE=50000

# Cleanup function to kill background processes
cleanup() {
    echo "Cleaning up..."
    pkill -f "_Server"
    exit
}
trap cleanup SIGINT SIGTERM

# Kill any leftover servers from previous crashed runs
pkill -f "_Server" > /dev/null 2>&1
sleep 1

# Check Perf Availability/Permissions
ENABLE_PERF=true
if ! perf stat -e cycles true >/dev/null 2>&1; then
    echo "WARNING: 'perf' lacks permissions or is missing. Disabling micro-architectural profiling."
    echo "Try: sudo sysctl -w kernel.perf_event_paranoid=1"
    ENABLE_PERF=false
else
    echo "Perf detected and has permissions. Profiling enabled."
fi

# Compile
echo "Compiling..."
make all
if [ $? -ne 0 ]; then
    echo "Compilation failed!"
    exit 1
fi

# CSV Header
echo "Implementation,MessageSize,Threads,Throughput_Gbps,Latency_us,Cycles,Instructions,L1_dcache_misses,LLC_misses,Context_Switches" > $RESULTS_FILE

SIZES=(1024 16384 65536 524288)
THREADS=(1 2 4 8)
IMPLS=("A1" "A2" "A3")

for IMPL in "${IMPLS[@]}"; do
    SERVER_BIN="./MT25058_Part_${IMPL}_Server"
    CLIENT_BIN="./MT25058_Part_${IMPL}_Client"

    for SIZE in "${SIZES[@]}"; do
        for THREAD in "${THREADS[@]}"; do
            PORT=$((PORT_BASE + SIZE/1024 + THREAD)) # Unique port helps avoid TIME_WAIT issues quickly reused
            
            echo "Running $IMPL: Size=$SIZE Threads=$THREAD Port=$PORT"

            # Start Server
            $SERVER_BIN $PORT $SIZE > server.log 2>&1 &
            SERVER_PID=$!
            
            # Give server time to start
            sleep 1
            if ! kill -0 $SERVER_PID > /dev/null 2>&1; then
                echo "ERROR: Server failed to start! Check server.log"
                cat server.log
                continue
            fi

            # Run Client with Perf
            # We explicitly ask for cycles, instructions, L1-dcache-misses, LLC-misses, context-switches
            PERF_OUTPUT="perf_${IMPL}_${SIZE}_${THREAD}.txt"
            CLIENT_OUTPUT="client_${IMPL}_${SIZE}_${THREAD}.txt"

            if [ "$ENABLE_PERF" = true ]; then
                # Check if perf is available/usable
                perf stat -x, -e cycles,instructions,L1-dcache-load-misses,cache-misses,context-switches -o $PERF_OUTPUT \
                    $CLIENT_BIN 127.0.0.1 $PORT $SIZE $THREAD $DURATION > $CLIENT_OUTPUT 2>&1
            else 
                # Run without perf
                echo "Running without perf..." > $PERF_OUTPUT
                $CLIENT_BIN 127.0.0.1 $PORT $SIZE $THREAD $DURATION > $CLIENT_OUTPUT 2>&1
            fi

            # Kill Server
            kill $SERVER_PID
            wait $SERVER_PID 2>/dev/null

            # Parse Client Output
            THPT=$(grep "Throughput:" $CLIENT_OUTPUT | awk '{print $2}')
            LAT=$(grep "Latency:" $CLIENT_OUTPUT | awk '{print $2}')

            # Parse Perf Output
            if [ "$ENABLE_PERF" = true ]; then
                CYCLES=$(grep "cycles" $PERF_OUTPUT | cut -d',' -f1)
                INSTR=$(grep "instructions" $PERF_OUTPUT | cut -d',' -f1)
                L1MISS=$(grep "L1-dcache-load-misses" $PERF_OUTPUT | cut -d',' -f1)
                LLCMISS=$(grep "cache-misses" $PERF_OUTPUT | cut -d',' -f1)
                CS=$(grep "context-switches" $PERF_OUTPUT | cut -d',' -f1)
            else
                CYCLES="0"
                INSTR="0"
                L1MISS="0"
                LLCMISS="0"
                CS="0"
            fi

            # Fallback for metric names if exact names failed (some VMs don't have LLC counters exposed)
            if [ -z "$CYCLES" ]; then CYCLES="0"; fi
            if [ -z "$INSTR" ]; then INSTR="0"; fi
            if [ -z "$L1MISS" ]; then L1MISS="0"; fi
            if [ -z "$LLCMISS" ]; then LLCMISS="0"; fi
            if [ -z "$CS" ]; then CS="0"; fi
            if [ -z "$THPT" ]; then THPT="0"; fi
            if [ -z "$LAT" ]; then LAT="0"; fi

            echo "$IMPL,$SIZE,$THREAD,$THPT,$LAT,$CYCLES,$INSTR,$L1MISS,$LLCMISS,$CS" >> $RESULTS_FILE
            
            # Cleanup logs
            rm server.log
        done
    done
done

echo "Experiments completed. Results in $RESULTS_FILE"

# Generate Plot Script with Hardcoded Values
if [ -f "MT25058_Part_D_Plots_Generator.py" ]; then
    echo "Generating MT25058_Part_D_Plots.py..."
    python3 MT25058_Part_D_Plots_Generator.py
    
    if [ -f "MT25058_Part_D_Plots.py" ]; then
        echo "Executing MT25058_Part_D_Plots.py to generate PNG files..."
        python3 MT25058_Part_D_Plots.py
    fi
fi

echo "Final Cleanup: Removing temporary .txt and .o files..."
rm -f *.txt *.o
# We keep the Results.csv and the Plot Generator/Output scripts as per requirements.

echo "All tasks completed successfully."
