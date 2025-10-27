#!/bin/bash

# Debug run script for client-server architecture
# This script helps run the applications with proper debugging

echo "=== Client-Server Debug Runner ==="
echo "This script will help you run and debug the client-server architecture"
echo ""

# Function to check if a port is in use
check_port() {
    local port=$1
    if lsof -Pi :$port -sTCP:LISTEN -t >/dev/null ; then
        echo "Port $port is in use"
        return 0
    else
        echo "Port $port is free"
        return 1
    fi
}

# Function to kill processes on specific ports
kill_port() {
    local port=$1
    echo "Killing processes on port $port..."
    lsof -ti:$port | xargs kill -9 2>/dev/null || true
}

# Function to run server
run_server() {
    echo "=== Starting Server ==="
    echo "Building server..."
    cd build
    make server 2>&1 | tee ../server_build.log
    if [ $? -ne 0 ]; then
        echo "Server build failed. Check server_build.log"
        return 1
    fi
    
    echo "Starting server..."
    ./server 2>&1 | tee ../server_debug.log &
    SERVER_PID=$!
    echo "Server started with PID: $SERVER_PID"
    echo "Server logs: server_debug.log"
    return 0
}

# Function to run client
run_client() {
    echo "=== Starting Client ==="
    echo "Building client..."
    cd build
    make client 2>&1 | tee ../client_build.log
    if [ $? -ne 0 ]; then
        echo "Client build failed. Check client_build.log"
        return 1
    fi
    
    echo "Starting client..."
    ./client 2>&1 | tee ../client_debug.log &
    CLIENT_PID=$!
    echo "Client started with PID: $CLIENT_PID"
    echo "Client logs: client_debug.log"
    return 0
}

# Function to run single player
run_single() {
    echo "=== Starting Single Player ==="
    echo "Building single player..."
    cd build
    make 2>&1 | tee ../single_build.log
    if [ $? -ne 0 ]; then
        echo "Single player build failed. Check single_build.log"
        return 1
    fi
    
    echo "Starting single player..."
    ./main 2>&1 | tee ../single_debug.log &
    SINGLE_PID=$!
    echo "Single player started with PID: $SINGLE_PID"
    echo "Single player logs: single_debug.log"
    return 0
}

# Function to monitor logs
monitor_logs() {
    echo "=== Monitoring Logs ==="
    echo "Press Ctrl+C to stop monitoring"
    echo ""
    
    # Monitor all log files
    tail -f debug.log server_debug.log client_debug.log single_debug.log 2>/dev/null
}

# Function to show help
show_help() {
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  server     - Run server only"
    echo "  client     - Run client only"
    echo "  single     - Run single player only"
    echo "  both       - Run both server and client"
    echo "  monitor    - Monitor all log files"
    echo "  clean      - Clean up processes and logs"
    echo "  ports      - Check port usage"
    echo "  help       - Show this help"
    echo ""
    echo "Examples:"
    echo "  $0 server    # Start server"
    echo "  $0 client    # Start client (in another terminal)"
    echo "  $0 both      # Start both server and client"
    echo "  $0 monitor   # Monitor logs"
    echo "  $0 clean     # Clean up everything"
}

# Function to clean up
cleanup() {
    echo "=== Cleaning Up ==="
    
    # Kill server and client processes
    echo "Killing server and client processes..."
    pkill -f "./server" 2>/dev/null || true
    pkill -f "./client" 2>/dev/null || true
    pkill -f "./main" 2>/dev/null || true
    
    # Kill processes on game ports
    kill_port 5555
    kill_port 5556
    kill_port 5557
    kill_port 5558
    
    # Clean up log files
    echo "Cleaning up log files..."
    rm -f debug.log server_debug.log client_debug.log single_debug.log
    rm -f server_build.log client_build.log single_build.log
    
    echo "Cleanup complete"
}

# Function to check ports
check_ports() {
    echo "=== Port Status ==="
    check_port 5555
    check_port 5556
    check_port 5557
    check_port 5558
}

# Main script logic
case "$1" in
    "server")
        run_server
        ;;
    "client")
        run_client
        ;;
    "single")
        run_single
        ;;
    "both")
        run_server
        sleep 2
        run_client
        ;;
    "monitor")
        monitor_logs
        ;;
    "clean")
        cleanup
        ;;
    "ports")
        check_ports
        ;;
    "help"|"--help"|"-h"|"")
        show_help
        ;;
    *)
        echo "Unknown command: $1"
        show_help
        exit 1
        ;;
esac
