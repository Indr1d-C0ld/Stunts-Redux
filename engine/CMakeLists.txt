cmake_minimum_required(VERSION 3.25)
project(stunts VERSION 1.3.1 LANGUAGES C CXX)

#   nucleo       simulazione deterministica a passo fisso, senza grafica né SDL
#   grafica      tela 960x540 a 256 colori indicizzati, modelli, mondo, cruscotto (senza SDL)
#   piattaforma  finestra, ingressi e suono con SDL3
#   app          il gioco; banco: prove a riga di comando; prove: doctest

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(STUNTS_FINESTRA "Compila la piattaforma SDL3 e il gioco" ON)
set(STUNTS_DATI "${CMAKE_CURRENT_SOURCE_DIR}/../data" CACHE STRING "Cartella dei dati")
set(STUNTS_MOD "${CMAKE_CURRENT_SOURCE_DIR}/../mod" CACHE STRING "Cartella delle mod comprese col gioco")
set(STUNTS_PISTE "${CMAKE_CURRENT_SOURCE_DIR}/../analisi/dos" CACHE STRING "Cartella dei TRK originali")

# stessa corsa bit per bit: niente contrazioni che cambiano gli arrotondamenti
add_compile_options(-ffp-contract=off $<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra> $<$<COMPILE_LANGUAGE:CXX>:-Wshadow>)
find_package(Threads REQUIRED)

if(WIN32)                                          # icona, versione e manifesto (UTF-8) in ogni eseguibile
  enable_language(RC)
  configure_file(piattaforma/windows/stunts.manifest ${CMAKE_CURRENT_BINARY_DIR}/stunts.manifest @ONLY)
  configure_file(piattaforma/windows/stunts.rc ${CMAKE_CURRENT_BINARY_DIR}/stunts.rc @ONLY)
  set(RISORSE ${CMAKE_CURRENT_BINARY_DIR}/stunts.rc)
endif()

add_library(nucleo STATIC nucleo/src/scheda.cpp nucleo/src/veste.cpp nucleo/src/assetto.cpp nucleo/src/maglia.cpp nucleo/src/veicolo.cpp nucleo/src/rilievo.cpp nucleo/src/meteo.cpp nucleo/src/campionato.cpp nucleo/src/danni.cpp nucleo/src/sportelli.cpp nucleo/src/pista.cpp
  nucleo/src/bozza.cpp nucleo/src/percorso.cpp nucleo/src/pilota.cpp nucleo/src/gara.cpp nucleo/src/stile.cpp nucleo/src/duello.cpp
  nucleo/src/salva.cpp nucleo/src/strati.cpp nucleo/src/pacco.cpp nucleo/src/nastro.cpp nucleo/src/replay.cpp nucleo/src/cronista.cpp nucleo/src/spettacolo.cpp nucleo/src/obiettivi.cpp nucleo/src/scuola.cpp)
target_include_directories(nucleo PUBLIC nucleo/include)
target_include_directories(nucleo SYSTEM PRIVATE terzi/tomlplusplus)
target_compile_definitions(nucleo PUBLIC STUNTS_VERSIONE="${PROJECT_VERSION}")

add_executable(banco app/banco.cpp ${RISORSE})
target_link_libraries(banco PRIVATE nucleo Threads::Threads)
target_compile_definitions(banco PRIVATE STUNTS_DATI="${STUNTS_DATI}" STUNTS_PISTE="${STUNTS_DATI}/piste|${STUNTS_PISTE}")

add_executable(piste EXCLUDE_FROM_ALL strumenti/piste.cpp)      # il costruttore di data/piste: serve solo a rifarle
target_link_libraries(piste PRIVATE nucleo Threads::Threads)
target_compile_definitions(piste PRIVATE STUNTS_DATI="${STUNTS_DATI}")

add_executable(circuiti EXCLUDE_FROM_ALL strumenti/circuiti.cpp)      # le piste corte della scuola: come sopra
target_link_libraries(circuiti PRIVATE nucleo)
target_compile_definitions(circuiti PRIVATE STUNTS_DATI="${STUNTS_DATI}")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/grafica/src/tela.cpp")
  file(GLOB GRAFICA_SRC CONFIGURE_DEPENDS grafica/src/*.cpp)
  add_library(grafica STATIC ${GRAFICA_SRC})
  target_include_directories(grafica PUBLIC grafica/include)
  target_link_libraries(grafica PUBLIC nucleo Threads::Threads)
  target_compile_options(grafica PRIVATE -O3)
  add_executable(foto app/foto.cpp ${RISORSE})                 # fotografie senza finestra, per le prove e il README
  target_link_libraries(foto PRIVATE grafica)
  target_compile_definitions(foto PRIVATE STUNTS_DATI="${STUNTS_DATI}" STUNTS_PISTE="${STUNTS_DATI}/piste|${STUNTS_PISTE}")
  file(GLOB GIOCO_SRC CONFIGURE_DEPENDS app/gioco*.cpp)    # il gioco senza SDL: menu, comandi, editor; si prova senza finestra
  add_library(gioco STATIC ${GIOCO_SRC} app/comandi.cpp app/disegno_pad.cpp piattaforma/src/sintesi.cpp)
  target_include_directories(gioco PUBLIC piattaforma/include app)
  target_link_libraries(gioco PUBLIC grafica)
  add_executable(volti EXCLUDE_FROM_ALL strumenti/volti.cpp)      # lo scultore dei ritratti: serve solo a rifarli
  target_link_libraries(volti PRIVATE grafica)
  target_compile_options(volti PRIVATE -O3 -ffast-math)
  add_executable(sagome EXCLUDE_FROM_ALL strumenti/sagome.cpp)    # le miniature delle auto per le icone: come sopra
  target_link_libraries(sagome PRIVATE grafica)
  target_compile_definitions(sagome PRIVATE STUNTS_DATI="${STUNTS_DATI}")
endif()
if(STUNTS_FINESTRA AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/app/main.cpp")
  find_package(SDL3 3.2 REQUIRED CONFIG COMPONENTS SDL3-shared)
  add_executable(stunts app/main.cpp app/pad.cpp piattaforma/src/finestra.cpp piattaforma/src/suono.cpp ${RISORSE})
  target_link_libraries(stunts PRIVATE gioco SDL3::SDL3-shared)
  set_target_properties(stunts PROPERTIES WIN32_EXECUTABLE ON)      # su Windows niente console dietro la finestra
  target_compile_definitions(stunts PRIVATE STUNTS_MOD="${STUNTS_MOD}" STUNTS_DATI="${STUNTS_DATI}" STUNTS_PISTE="${STUNTS_PISTE}")
endif()

enable_testing()
file(GLOB PROVE_SRC CONFIGURE_DEPENDS test/*.cpp)
if(PROVE_SRC)
  add_executable(prove ${PROVE_SRC} ${RISORSE})
  target_include_directories(prove SYSTEM PRIVATE terzi/doctest)
  target_link_libraries(prove PRIVATE nucleo)
  if(TARGET gioco)
    target_link_libraries(prove PRIVATE gioco)
  endif()
  target_compile_definitions(prove PRIVATE STUNTS_MOD="${STUNTS_MOD}" STUNTS_DATI="${STUNTS_DATI}" STUNTS_PISTE="${STUNTS_PISTE}")
  add_test(NAME prove COMMAND prove)
endif()
