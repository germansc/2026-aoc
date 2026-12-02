# Run `just` to list recipes.
default:
   @just --list

# Build a specific day solution
build dayXX EXTRA_FLAGS="":
    make -B EXTRA_FLAGS={{EXTRA_FLAGS}} build/{{dayXX}}

# Run a specific day solution (never with the debug flag)
run dayXX: (build dayXX)
    ./build/{{dayXX}}

# Run a day solution piping through its test input (always with the debug flag)
test dayXX:(build dayXX "-DDEBUG")
    ./build/{{dayXX}} < {{dayXX}}.test

# Clean the repo
clean:
    make clean
