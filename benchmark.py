import socket
import threading
import time
import sys

# Configuration
HOST = '127.0.0.1'
PORT = 6379
NUM_THREADS = 1
REQUESTS_PER_THREAD = 100000


def worker(thread_id, results):
    success_count = 0
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))
        
        # Pipelining: Build one massive payload of all commands
        payload = ""
        for i in range(REQUESTS_PER_THREAD):
            key = f"key_{thread_id}_{i}"
            payload += f"SET {key} val_{i} EX 60\n"
            payload += f"GET {key}\n"
            
        # Send the entire payload in one burst
        s.sendall(payload.encode('utf-8'))
        
        # Read the massive bulk response back
        # We expect 2 responses ("OK\n" and '"val_i"\n') per request loop
        expected_responses = REQUESTS_PER_THREAD * 2
        responses_received = 0
        
        buffer = ""
        while responses_received < expected_responses:
            data = s.recv(4096).decode('utf-8')
            if not data:
                break
            buffer += data
            
            # Count the number of newlines (each newline is one response)
            newlines = buffer.count('\n')
            responses_received += newlines
            # We don't bother strictly validating the text here to keep the benchmark fast,
            # we just count that the server replied the correct number of times.
            success_count += newlines
            
            # Clear the buffer to save memory
            buffer = buffer[buffer.rfind('\n')+1:]
                
        s.close()
    except Exception as e:
        print(f"Thread {thread_id} error: {e}")
        
    results[thread_id] = success_count

def run_benchmark():
    print(f"Starting benchmark: {NUM_THREADS} threads, {REQUESTS_PER_THREAD * 2} ops per thread.")
    
    threads = []
    results = [0] * NUM_THREADS
    
    start_time = time.time()
    
    # Launch threads
    for i in range(NUM_THREADS):
        t = threading.Thread(target=worker, args=(i, results))
        threads.append(t)
        t.start()
        
    # Wait for all to finish
    for t in threads:
        t.join()
        
    end_time = time.time()
    
    total_ops = sum(results)
    duration = end_time - start_time
    ops_per_second = total_ops / duration if duration > 0 else 0
    
    print("\n--- Benchmark Results ---")
    print(f"Total Operations : {total_ops}")
    print(f"Time Elapsed     : {duration:.4f} seconds")
    print(f"Throughput       : {ops_per_second:.2f} OPS")

if __name__ == "__main__":
    run_benchmark()
