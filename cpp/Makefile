CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror
INCLUDES = -Iinclude
NAME = sky_solver

SRCS = src/main.cpp \
       src/Puzzle.cpp \
       src/Solver.cpp \
       src/PatternCache.cpp

OBJS = $(SRCS:src/%.cpp=build/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf build

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
