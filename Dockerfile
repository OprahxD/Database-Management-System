# Stage 1: Build Environment
FROM ubuntu:22.04 AS builder

# Install necessary build tools
RUN apt-get update && \
    apt-get install -y build-essential cmake && \
    rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /app

# Copy the source code and CMake configuration
COPY CMakeLists.txt .
COPY include/ ./include/
COPY src/ ./src/

# Compile the project
RUN mkdir build && cd build && \
    cmake .. && \
    make

# Stage 2: Minimal Runtime Environment
FROM ubuntu:22.04

# Create a non-root user for security
RUN useradd -m redisclone
USER redisclone
WORKDIR /home/redisclone

# Copy only the compiled binary from the builder stage
COPY --from=builder /app/build/redis_clone .

# Expose the standard Redis port
EXPOSE 6379

# Start the server
ENTRYPOINT ["./redis_clone"]
