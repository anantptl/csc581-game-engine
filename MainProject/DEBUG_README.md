# Debug System for Client-Server Architecture

This document explains the comprehensive debug system added to help identify and resolve issues in the client-server architecture.

## Overview

The debug system provides:
- **Comprehensive logging** with timestamps and component identification
- **Memory tracking** to detect leaks and invalid allocations
- **Entity lifecycle tracking** to catch use-after-free bugs
- **Network message flow tracking** to debug communication issues
- **Thread synchronization monitoring** to detect race conditions
- **Performance monitoring** to identify bottlenecks
- **Crash handling** with stack traces and memory dumps

## Files Added

### Core Debug System
- `src/debug_system.h` - Debug system header with macros and classes
- `src/debug_system.cpp` - Debug system implementation
- `debug_config.h` - Debug configuration and feature flags

### Debug Tools
- `debug_run.sh` - Script to run and monitor applications
- `DEBUG_README.md` - This documentation

## Quick Start

### 1. Build the Project
```bash
cd MainProject
mkdir -p build
cd build
cmake ..
make
```

### 2. Run with Debug Monitoring
```bash
# Run server
../debug_run.sh server

# In another terminal, run client
../debug_run.sh client

# Monitor logs in real-time
../debug_run.sh monitor
```

### 3. Check Debug Output
- **Console output**: Real-time debug messages
- **debug.log**: Comprehensive log file with timestamps
- **Application-specific logs**: server_debug.log, client_debug.log, etc.

## Debug Features

### 1. Logging System
```cpp
DEBUG_LOG("Component", "Debug message");
INFO_LOG("Component", "Info message");
WARNING_LOG("Component", "Warning message");
ERROR_LOG("Component", "Error message");
CRITICAL_LOG("Component", "Critical error");
```

### 2. Memory Tracking
```cpp
TRACK_ALLOCATION("Entity", sizeof(Entity), entityPtr);
TRACK_DEALLOCATION("Entity", entityPtr);
```

### 3. Entity Tracking
```cpp
TRACK_ENTITY_CREATION("Player", entityPtr);
TRACK_ENTITY_DESTRUCTION("Player", entityPtr);
TRACK_ENTITY_ACCESS("update", entityPtr);
```

### 4. Network Tracking
```cpp
TRACK_NETWORK_MSG("SEND", "MOVEMENT", messageSize);
TRACK_NETWORK_ERROR("connect", "Connection failed");
```

### 5. Thread Tracking
```cpp
TRACK_THREAD_START("ServerLoop");
TRACK_THREAD_END("ServerLoop");
TRACK_MUTEX_LOCK("EntityManager::mutex");
TRACK_MUTEX_UNLOCK("EntityManager::mutex");
```

### 6. Performance Tracking
```cpp
START_TIMER("EntityUpdate");
// ... code ...
END_TIMER("EntityUpdate");
```

### 7. Validation Macros
```cpp
VALIDATE_POINTER(ptr, "Component");
VALIDATE_ENTITY_ID(id, "Component");
DEBUG_ASSERT(condition, "Component", "Assertion message");
```

## Debug Configuration

Edit `debug_config.h` to enable/disable specific debug features:

```cpp
// Debug levels (0=off, 1=minimal, 2=normal, 3=verbose)
#define DEBUG_LEVEL_NETWORK 2
#define DEBUG_LEVEL_ENTITY 2
#define DEBUG_LEVEL_MEMORY 2

// Enable/disable features
#define ENABLE_MEMORY_TRACKING 1
#define ENABLE_ENTITY_TRACKING 1
#define ENABLE_NETWORK_TRACKING 1
```

## Common Issues and Solutions

### 1. Segmentation Faults
**Symptoms**: Application crashes with segfault
**Debug Steps**:
1. Check `debug.log` for the last operations before crash
2. Look for "NULL POINTER ACCESS" or "INVALID ENTITY ID" messages
3. Check memory tracking for leaked allocations
4. Review stack trace in crash handler output

**Common Causes**:
- Accessing destroyed entities
- Null pointer dereferences
- Use-after-free in entity management

### 2. std::bad_alloc
**Symptoms**: Out of memory errors
**Debug Steps**:
1. Check memory statistics in debug output
2. Look for memory leaks in allocation tracking
3. Monitor entity creation/destruction patterns

**Common Causes**:
- Memory leaks in entity management
- Excessive entity creation without cleanup
- Large texture allocations

### 3. Network Communication Issues
**Symptoms**: Client can't connect, messages not received
**Debug Steps**:
1. Check network initialization logs
2. Monitor network message flow
3. Verify port availability
4. Check for network timeout errors

**Common Causes**:
- Port conflicts
- Network initialization failures
- Message serialization/deserialization errors

### 4. Thread Synchronization Issues
**Symptoms**: Race conditions, deadlocks, inconsistent state
**Debug Steps**:
1. Monitor mutex lock/unlock patterns
2. Check thread lifecycle tracking
3. Look for deadlock indicators

**Common Causes**:
- Missing mutex locks
- Deadlock in entity access
- Race conditions in network handling

## Debug Script Usage

### Basic Commands
```bash
# Start server
./debug_run.sh server

# Start client
./debug_run.sh client

# Start both server and client
./debug_run.sh both

# Monitor all logs
./debug_run.sh monitor

# Check port usage
./debug_run.sh ports

# Clean up processes and logs
./debug_run.sh clean
```

### Advanced Usage
```bash
# Start server and monitor logs
./debug_run.sh server &
./debug_run.sh monitor

# Check for port conflicts before starting
./debug_run.sh ports
./debug_run.sh server
```

## Log Analysis

### Log Format
```
[2024-01-15 14:30:25.123] [INFO] [NetworkManager] Client initialized successfully
[2024-01-15 14:30:25.124] [DEBUG] [EntityManager] Creating entity at position (100, 200)
[2024-01-15 14:30:25.125] [ERROR] [NetworkManager] Failed to send message: Connection refused
```

### Key Log Patterns to Look For
- **ERROR/CRITICAL**: Immediate attention required
- **NULL POINTER**: Potential segfault cause
- **INVALID ENTITY ID**: Use-after-free issue
- **MEMORY LEAK**: Resource cleanup problem
- **NETWORK ERROR**: Communication failure
- **MUTEX DEADLOCK**: Thread synchronization issue

## Performance Monitoring

The debug system tracks performance metrics:
- Entity update times
- Network message processing
- Memory allocation patterns
- Thread execution times

View performance statistics in the debug output or log files.

## Troubleshooting Guide

### 1. Application Won't Start
- Check SDL initialization logs
- Verify dependencies are installed
- Check port availability for networked applications

### 2. Random Crashes
- Enable all debug features
- Run with crash handler enabled
- Check for memory corruption patterns

### 3. Network Issues
- Verify ZeroMQ installation
- Check firewall settings
- Monitor network message flow

### 4. Performance Issues
- Enable performance tracking
- Monitor frame times and update cycles
- Check for memory allocation spikes

## Best Practices

1. **Always run with debug enabled** during development
2. **Monitor logs regularly** for early warning signs
3. **Use validation macros** to catch issues early
4. **Enable memory tracking** to prevent leaks
5. **Monitor network flow** for communication issues
6. **Check performance metrics** for optimization opportunities

## Integration with Development Workflow

1. **Development**: Run with full debug logging
2. **Testing**: Use debug script to monitor multiple instances
3. **Debugging**: Analyze logs to identify root causes
4. **Performance**: Use performance tracking for optimization
5. **Release**: Disable debug features for production builds

This debug system should help you identify and resolve the segfaults, memory issues, and other problems in your client-server architecture. Start with the basic logging and gradually enable more features as needed.
