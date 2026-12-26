# Use -f android/aidll/Makefile -f android/aidll/aim_probe.mk with matching OUT and SOURCE_ROOT.
.PHONY: aim-probe
aim-probe: $(OUT)/aim-probe
$(OUT)/aim-probe: $(COMPONENT_DIR)/aim_probe.cpp $(OBJECTS)
	$(CXX) $(FLAGS) $< $(OBJECTS) -Wl,-z,max-page-size=16384 -o $@
