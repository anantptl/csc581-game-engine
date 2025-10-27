#!/bin/bash

# Script to kill existing game server processes

echo "Checking for existing server processes on ports 5555-5558..."

# Find processes using the game server ports
PIDS=$(lsof -t -i :5555 -i :5556 -i :5557 -i :5558 2>/dev/null)

if [ -z "$PIDS" ]; then
    echo "No server processes found on ports 5555-5558"
    exit 0
fi

echo "Found server processes: $PIDS"

# Kill the processes
for PID in $PIDS; do
    echo "Killing process $PID..."
    kill $PID
    sleep 1
    
    # Check if process is still running
    if kill -0 $PID 2>/dev/null; then
        echo "Process $PID still running, force killing..."
        kill -9 $PID
    fi
done

echo "Server cleanup complete"
