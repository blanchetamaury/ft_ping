C=cc

CFLAGS= -Wall -Werror -Wextra -g -Iinclude/
ASAN_FLAGS = -fsanitize=address

SRC= srcs/main.c srcs/print.c srcs/signal.c srcs/init.c srcs/package.c srcs/parsing.c srcs/ipv.c srcs/utils.c srcs/loop.c

OBJ= $(SRC:%.c=%.o)
DEBUG_OBJ= $(SRC:%.c=%.debug.o)

NAME=ft_ping

all: $(NAME)

$(NAME): $(OBJ)
	$(C) -o $(NAME) $^ $(CFLAGS)

$(OBJ): include/ping.h

%.debug.o: %.c include/ping.h
	$(C) $(CFLAGS) $(ASAN_FLAGS) -c $< -o $@

perm: $(NAME)
	sudo setcap cap_net_raw+ep ./ft_ping

debug: $(DEBUG_OBJ)
	$(C) -o $(NAME) $^ $(CFLAGS) $(ASAN_FLAGS)

test: $(NAME)
	sh tests/test_ping.sh

clean:
	rm -f $(OBJ) $(DEBUG_OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re test perm debug
