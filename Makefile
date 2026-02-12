NAME= examWebServ
CFLAGS= -Wall -Wextra -Werror
SRCS= $(shell find . -type f -name '*.c')
OBJS= $(SRCS:.c=.o)
RMVS= $(shell find . -type f -name '*.o')
CC= cc

all : $(NAME)
	@echo "\e[0;033m]Compilation Success for $(NAME)."

$(NAME) : $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)
	@echo "\e[0;032m]Linking Success ."

%.o : %.c
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "\e[0;032m]Compiling Success ."

clean : 
	@rm -rf $(RMVS)
	@echo "\e[0;031m]Cleaning ..."


fclean : clean
	@rm -rf $(NAME)
	@echo "\e[0;031m]Fcleaing ..."
