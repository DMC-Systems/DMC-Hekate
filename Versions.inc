# DMC Hekate version. Shown to the user and used for updates.
DMCVERSION := 0.1.0

# IPL version.
# This is only the number that the chainloader compares. hekate launches
# bootloader/update.bin if its version is higher than the own one, and replaces
# it if it is lower. It has to stay above every hekate release. Do not use it
# for display.
BLVERSION_MAJOR := 9
BLVERSION_MINOR := 0
BLVERSION_HOTFX := 0
BLVERSION_REL   := 0

# hekate version that DMC Hekate is based on.
BASEVERSION_MAJOR := 6
BASEVERSION_MINOR := 5
BASEVERSION_HOTFX := 6

# Nyx Version.
NYXVERSION_MAJOR := 1
NYXVERSION_MINOR := 9
NYXVERSION_HOTFX := 5
NYXVERSION_REL   := 0
