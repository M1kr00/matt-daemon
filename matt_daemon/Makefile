NAME := Matt_daemon

CXX := g++

CPP_VERSION := 20

CXXFLAGS = -g -std=c++$(CPP_VERSION) -Wall -Werror -Wextra

ifdef BONUS
CXXFLAGS += -DBONUS
endif

PROJECT_FOLDER := $(patsubst %/,%,$(dir $(realpath $(lastword $(MAKEFILE_LIST)))))

SRCS_FOLDER = $(PROJECT_FOLDER)/src
HDRS_FOLDER = $(PROJECT_FOLDER)/headers
OBJS_FOLDER = $(PROJECT_FOLDER)/.objects

DEPS = -I $(HDRS_FOLDER)

rwildcard=$(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

HDRS := $(call rwildcard, $(HDRS_FOLDER), *.hpp)
SRCS := $(call rwildcard, $(SRCS_FOLDER), *.cpp)
OBJS := $(patsubst $(SRCS_FOLDER)/%.cpp, $(OBJS_FOLDER)/%.o,$(SRCS))

OBJS_DIRS := $(sort $(dir $(OBJS)))

CERT_PATH := /MD/certs

all: $(NAME)

$(OBJS_DIRS):
	@mkdir -p $@

$(OBJS_FOLDER)/%.o: $(SRCS_FOLDER)/%.cpp $(HDRS) | $(OBJS_DIRS)
	@$(CXX) $(CXXFLAGS) $(DEPS) -c $< -o $@ -lssl -lcrypto

$(NAME): $(OBJS)
	$(CXX) $(CCXXFLAGS)  $(OBJS) $(LDFLAGS) -o $@ -lssl -lcrypto
	docker exec -it mattdaemon pkill $(NAME) || true
	cp $(PROJECT_FOLDER)/$(NAME) $(PROJECT_FOLDER)/files/$(NAME) 
ifdef BONUS
	docker exec -it mattdaemon mkdir -p $(CERT_PATH)
	docker exec -it mattdaemon openssl req -x509 -newkey rsa:2048 -keyout $(CERT_PATH)/key.pem -out $(CERT_PATH)/cert.pem -sha256 -days 365 -nodes -subj "/CN=localhost"
endif

run: all
	docker exec -it mattdaemon /MD/$(NAME)

clean:
	rm -rf $(OBJS_FOLDER)

fclean: clean
	docker exec -it mattdaemon pkill $(NAME) || true
	docker exec -it mattdaemon rm -rf /var/lock/matt_daemon.lock /var/log/-matt_daemon $(CERT_PATH)
	rm -f $(PROJECT_FOLDER)/$(NAME) $(PROJECT_FOLDER)/files/$(NAME)

re: fclean all

clean_launch: all
	docker exec -it mattdaemon rm -rf /var/lock/matt_daemon.lock /var/log/-matt_daemon
	docker exec -it mattdaemon pkill $(NAME) || true
	docker exec -it mattdaemon /MD/$(NAME)

.PHONY: all clean fclean re help