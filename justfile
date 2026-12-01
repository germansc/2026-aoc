# Run `just` to list recipes.
default:
   @just --list

# Build a specific day solution
build dayXX:
    make build/{{dayXX}}

# Run a specific day solution
run dayXX: (build dayXX)
    ./build/{{dayXX}}

# Run a day solution piping through its test input.
test dayXX: (build dayXX)
    ./build/{{dayXX}} < {{dayXX}}.test

# Clean the repo
clean:
    make clean
