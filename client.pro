QT += widgets
QT += svg
QT += printsupport
QT += xml
requires(qtConfig(combobox))

HEADERS     = \
    client/grid.h \
    client/heatingtab.h \
    client/mainwindow.h \
    client/controllerclient.h \
    client/plasmapowerclient.h \
    client/plasmapowertab.h \
    client/powerrouterclient.h \
    client/processlogger.h \
    client/processrunner.h \
    client/processtab.h \
    client/rfpp.h \
    client/shutterclient.h \
    client/slotll.h \
    client/sputteringrates.h \
    client/systemviewtab.h \
    client/vacuumcomponent.h \
    client/motor.h \
    client/vacuumcomponentlabel.h \
    client/waferhandlingclient.h \
    client/waferhandlingtab.h \
    common/convergence.h \
    common/debugging.h \
    common/config_parser.h \
    common/comms.h \
    common/heat_ps.h \
    common/mdx.h \
    common/modbus.h \
    common/optris.h \
    common/pid.h \
    common/process.h \
    common/processitem.h \
    common/processitemview.h \
    common/rio.h \
    common/airdist.h \
    common/cryotemp.h \
    common/pfeiffer.h \
    common/states.h \
    common/vat.h \
    common/waferhandling.h \
    controller/controller.h \
    specific/components.h \
    client/client.h \
    common/robot.h \
    client/logtab.h \
    qcustomplot-source/qcustomplot.h \
    specific/specific_chambers.h

SOURCES     = \
    client/client.c \
    client/controllerclient.c \
    client/heatingtab.cpp \
    client/main.cpp \
    client/mainwindow.cpp \
    client/mfc.c \
    client/motor.c \
    client/plasmapowerclient.c \
    client/plasmapowertab.cpp \
    client/powerrouterclient.c \
    client/processlogger.cpp \
    client/processrunner.cpp \
    client/processtab.cpp \
    client/rfpp.c \
    client/shutterclient.c \
    client/slotll.cpp \
    client/sputteringrates.cpp \
    client/systemviewtab.cpp \
    client/vacuumcomponent.cpp \
    client/vacuumcomponentlabel.cpp \
    client/waferhandlingclient.c \
    client/waferhandlingtab.cpp \
    common/common.c \
    common/debugging.c \
    common/config_parser.c \
    common/heat_ps.c \
    common/mdx.c \
    common/optris.c \
    common/pid.c \
    common/process.cpp \
    common/processitem.cpp \
    common/processitemview.cpp \
    common/requests.c \
    common/status.c \
    common/utils.c \
    common/comms.c \
    common/modbus.c \
    common/rio.c \
    common/airdist.c \
    common/cryotemp.c \
    common/pfeiffer.c \
    common/vat.c \
    common/waferhandling.c \
    specific/components.c \
    specific/chamber_sputt.c \
    specific/chamber_robot.c \
    specific/chamber_ll.c \
    specific/cryo_compressor_pump.c \
    specific/prim_pump.c \
    specific/data_sources.c \
    specific/bans.c \
    common/robot.c \
    client/logtab.cpp \
    qcustomplot-source/qcustomplot.cpp

# install
target.path = "/home/spintec-depot/convergence/client_build"
INSTALLS += target

RESOURCES += \
    client/resources.qrc
