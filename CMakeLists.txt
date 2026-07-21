#--------------------------------------------------------
# The CMakeLists.txt for: uGfxMask
# Author(s): Tyler Errico
#--------------------------------------------------------

SET(SRC
  GfxMask.cpp
  GfxMask_Info.cpp
  main.cpp
)

ADD_EXECUTABLE(uGfxMask ${SRC})

TARGET_LINK_LIBRARIES(uGfxMask
  ${MOOS_LIBRARIES}
  apputil
  mbutil
  m
  pthread)
