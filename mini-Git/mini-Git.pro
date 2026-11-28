TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle
CONFIG -= qt

SOURCES += \
        Commands/add.cpp \
        Commands/checkout.cpp \
        Commands/commitcommand.cpp \
        Commands/init.cpp \
        Commands/stash.cpp \
        Commands/status.cpp \
        Core/branch.cpp \
        Core/commit.cpp \
        Core/filemanager.cpp \
        Core/repository.cpp \
        DataStructures/iterator.cpp \
        DataStructures/linkedlist.cpp \
        DataStructures/queue.cpp \
        DataStructures/stack.cpp \
        Sorting/sorting.cpp \
        main.cpp

HEADERS += \
    Commands/add.h \
    Commands/checkout.h \
    Commands/commitcommand.h \
    Commands/init.h \
    Commands/stash.h \
    Commands/status.h \
    Core/branch.h \
    Core/commit.h \
    Core/filemanager.h \
    Core/repository.h \
    DataStructures/iterator.h \
    DataStructures/linkedlist.h \
    DataStructures/queue.h \
    DataStructures/stack.h \
    Sorting/sorting.h
