cmake_minimum_required(VERSION 3.15)

project(mdJucePlugin VERSION ${CMAKE_PROJECT_VERSION})

execute_process(COMMAND git rev-parse --short=12 HEAD WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
	OUTPUT_VARIABLE MDMM_DIAGNOSTICS_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT MDMM_DIAGNOSTICS_REVISION)
	set(MDMM_DIAGNOSTICS_REVISION "source-archive")
endif()
execute_process(COMMAND git diff --quiet HEAD WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
	RESULT_VARIABLE MDMM_DIAGNOSTICS_DIRTY ERROR_QUIET)
if(MDMM_DIAGNOSTICS_DIRTY)
	string(APPEND MDMM_DIAGNOSTICS_REVISION "-modified")
endif()
add_compile_definitions(MDMM_DIAGNOSTICS_REVISION="${MDMM_DIAGNOSTICS_REVISION}")

# Shown in the settings, to tell this fork from the original plug-ins.
set(MDMM_FORK_VERSION "1.0.1")
add_compile_definitions(MDMM_FORK_VERSION="${MDMM_FORK_VERSION}")

set(SOURCES
	mdComputerKeyboard.cpp mdComputerKeyboard.h
	mdController.cpp mdController.h
	mdEditor.cpp mdEditor.h
	mdFrontPanelPresentation.h
	mdLcdGesture.h
	mdLcdInteractionModel.cpp mdLcdInteractionModel.h
	mdLcdViewport.h
	mdPixelPerfectPanel.cpp mdPixelPerfectPanel.h
	mdPanelAffordances.h
	mdPanelMidiController.cpp mdPanelMidiController.h
	mdPanelMidiDriver.cpp mdPanelMidiDriver.h
	mdPanelMidiService.cpp mdPanelMidiService.h
	mdPanelMidiMap.cpp mdPanelMidiMap.h
	mdPluginEditorState.cpp mdPluginEditorState.h
	mdProductSkinPolicy.h
	mdProductSkins.h
	mdMachineTable.cpp mdMachineTable.h
	mdPanelDefaults.cpp mdPanelDefaults.h
	mdPatternMidi.cpp mdPatternMidi.h
	mdSequencerModel.cpp mdSequencerModel.h
	mdSequencerView.cpp mdSequencerView.h
	mdPluginProcessor.cpp mdPluginProcessor.h
	mdStandalonePlusDrivePersistence.cpp mdStandalonePlusDrivePersistence.h
	mdStorageImage.cpp mdStorageImage.h
	mdPluginEntry.cpp

	parameterDescriptions_md.json parameterDescriptions_mm.json

	skins/mdDefault/mdDefault.rml
	skins/mdDefault/mdKnobs.rcss
	skins/mdDefault/mdDefault.rcss
	skins/mmSfx60/mmSfx60.rml
	skins/mmSfx60/mmKnobAtlas.svg
	skins/mmSfx60/mmKnobs.rcss
	skins/mmSfx60/mmSfx60.rcss
	mdSettingsPanelFeel.cpp mdSettingsPanelFeel.h
	mdSettingsKeyboard.cpp mdSettingsKeyboard.h
	mdSettingsPanelMidi.cpp mdSettingsPanelMidi.h
	mdSettingsAudioInput.cpp mdSettingsAudioInput.h
)

set(COMMON_ASSETS
	"../../../framework/juce/jucePluginData/elektronKnobBlankAtlas.png"
	"../../../framework/juce/jucePluginData/elektronMasterKnobAtlas.png"
	"../../../framework/juce/jucePluginData/elektronButtonBevelAtlas.png"
	"../../../framework/juce/jucePluginData/elektronLedLens.png"
	"../../../framework/juce/jucePluginData/elektronLedLensSoft.png"
	"../../../framework/juce/jucePluginData/elektronPlayTriangle.png"
	"parameterDescriptions_md.json"
	"parameterDescriptions_mm.json"
	"../../../framework/juce/jucePluginData/elektron_panel.rcss"
	"../../../framework/juce/jucePluginData/elektron_materials.rcss")
file(GLOB MD_SKIN_ASSETS CONFIGURE_DEPENDS
	"skins/mdDefault/*.png" "skins/mdDefault/*.rml" "skins/mdDefault/*.rcss"
	"skins/mdDefault/*.ttf" "skins/mdDefault/*.lua")
file(GLOB MM_SKIN_ASSETS CONFIGURE_DEPENDS
	"skins/mmSfx60/*.png" "skins/mmSfx60/*.rml" "skins/mmSfx60/*.rcss"
	"skins/mmSfx60/*.ttf" "skins/mmSfx60/*.lua")

# The dark panels are the light ones with their own stylesheets on top, so they cannot drift apart.
function(createDarkSkin _source _name _outVar)
	set(input "${CMAKE_CURRENT_SOURCE_DIR}/skins/${_source}/${_source}.rml")
	set(output "${CMAKE_CURRENT_BINARY_DIR}/skins/${_name}.rml")
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
	file(READ "${input}" rml)
	set(anchor "<link type=\"text/rcss\" href=\"elektron_materials.rcss\"/>")
	string(FIND "${rml}" "${anchor}" position)
	if(position EQUAL -1)
		message(FATAL_ERROR "${input} has no place for the dark stylesheet")
	endif()
	string(REPLACE "${anchor}" "${anchor}\n\t\t<link type=\"text/rcss\" href=\"darkDialogs.rcss\"/>\n\t\t<link type=\"text/rcss\" href=\"${_name}.rcss\"/>" rml "${rml}")
	file(GENERATE OUTPUT "${output}" CONTENT "${rml}")
	set(${_outVar} "${output}" "skins/${_name}/${_name}.rcss" "skins/darkDialogs.rcss" PARENT_SCOPE)
endfunction()
createDarkSkin(mdDefault mdDark MD_DARK_ASSETS)
createDarkSkin(mmSfx60 mmDark MM_DARK_ASSETS)

juce_add_binary_data(mdJucePlugin_BinaryData SOURCES
	${COMMON_ASSETS} "tus_settings_gui_Machinedrum.rml"
	"tus_settings_panelmidi_Machinedrum.rml"
	"tus_settings_keyboard_Machinedrum.rml"
	"tus_settings_dspaudio_Machinedrum.rml" ${MD_SKIN_ASSETS} ${MD_DARK_ASSETS})
juce_add_binary_data(mmJucePlugin_BinaryData SOURCES
	${COMMON_ASSETS} "tus_settings_gui_Monomachine.rml"
	"tus_settings_panelmidi_Monomachine.rml"
	"tus_settings_keyboard_Monomachine.rml"
	"tus_settings_dspaudio_Monomachine.rml" ${MM_SKIN_ASSETS} ${MM_DARK_ASSETS})

if(APPLE)
	list(APPEND SOURCES mdPanelKeyboard_mac.mm)
endif()

createJucePlugin(mdJucePlugin "Gearmulator MD" TRUE "Tmdr" mdJucePlugin_BinaryData mdLib)
createJucePlugin(mmJucePlugin "Gearmulator MM" TRUE "Tmno" mmJucePlugin_BinaryData mdLib)

# Hosts list this fork under its own name. They find a plug-in in a project by its IDs, which stay the same, as do the
# file names. The standalone keeps the old name, as it names the file with its settings and memory.
function(setHostName _target _name)
	get_target_property(definitions ${_target} INTERFACE_COMPILE_DEFINITIONS)
	set(name "$<TARGET_PROPERTY:${_target},JUCE_PLUGIN_NAME>")
	# JUCE exports the name twice: here, and with the target's own definitions but for those that match a filter.
	foreach(expected "JucePlugin_Name=\"${name}\"" ",EXCLUDE,JucePlugin_Build_|")
		string(FIND "${definitions}" "${expected}" position)
		if(position EQUAL -1)
			message(FATAL_ERROR "${_target} does not export its name as expected")
		endif()
	endforeach()
	string(REPLACE ",EXCLUDE,JucePlugin_Build_|" ",EXCLUDE,JucePlugin_Name|JucePlugin_Build_|"
		definitions "${definitions}")
	string(REPLACE "JucePlugin_Name=\"${name}\""
		"JucePlugin_Name=\"$<IF:$<STREQUAL:$<TARGET_PROPERTY:JUCE_TARGET_KIND_STRING>,App>,${name},${_name}>\""
		definitions "${definitions}")
	set_target_properties(${_target} PROPERTIES INTERFACE_COMPILE_DEFINITIONS "${definitions}")
endfunction()
setHostName(mdJucePlugin "MDMM-Metcha Machinedrum")
setHostName(mmJucePlugin "MDMM-Metcha Monomachine")

# MD/MM expose an optional stereo input to plug-in hosts. Starting the
# standalone with that input active makes CoreAudio combine the built-in input
# and output devices on common Mac setups, which can consume the real-time
# deadline. Keep the input selectable, but start new standalone configurations
# with output only.
foreach(plugin_target mdJucePlugin mmJucePlugin)
	target_compile_definitions(${plugin_target} PUBLIC
		JUCE_STANDALONE_PLUGIN_AUTO_OPEN_AUDIO_INPUT=0
		JUCE_VST3_EMULATE_MIDI_PC_WITH_PROGRAMS=1)
endforeach()

# JUCE can populate bundle resources after its first ad-hoc signing pass on
# macOS. Re-sign the completed VST3 and Standalone bundles so hosts and Finder
# do not reject their final on-disk contents.
if(APPLE)
	foreach(plugin_target
		mdJucePlugin_VST3 mmJucePlugin_VST3
		mdJucePlugin_AU mmJucePlugin_AU
		mdJucePlugin_Standalone mmJucePlugin_Standalone)
		if(TARGET ${plugin_target})
			add_custom_command(TARGET ${plugin_target} POST_BUILD
				COMMAND /usr/bin/codesign --force --deep --sign -
					"$<TARGET_BUNDLE_DIR:${plugin_target}>"
				COMMENT "Ad-hoc signing completed ${plugin_target} bundle"
				VERBATIM
			)
		endif()
	endforeach()
endif()

# Build an independent MM product from the shared editor/controller code.
target_compile_definitions(mmJucePlugin PRIVATE MD_JUCEPLUGIN_MONOMACHINE=1)

if(BUILD_TESTING)
	foreach(product md mm)
		add_executable(${product}PanelKeyboardTest mdPanelKeyboardTest.cpp)
		if(APPLE)
			target_sources(${product}PanelKeyboardTest PRIVATE mdPanelKeyboardTest_mac.mm)
		endif()
		if(product STREQUAL "mm")
			target_compile_definitions(${product}PanelKeyboardTest PRIVATE MD_KEYBOARD_TEST_MM=1)
		endif()
		target_include_directories(${product}PanelKeyboardTest PRIVATE
			"${CMAKE_SOURCE_DIR}/source" "${CMAKE_SOURCE_DIR}/source/elektron/md")
		target_link_libraries(${product}PanelKeyboardTest PRIVATE ${product}JucePlugin
			jucePluginEditorLib juceRmlUi juceUiLib juce_plugin_modules mdLib)
		add_test(NAME ${product}PanelKeyboardTest COMMAND ${product}PanelKeyboardTest)
		set_tests_properties(${product}PanelKeyboardTest PROPERTIES
			LABELS "IntegrationTest;Panel;KeyboardInput")
		set_property(TARGET ${product}PanelKeyboardTest PROPERTY FOLDER "Elektron/test")
	endforeach()

	juce_add_plugin(mdProgramChangeProbe
		PRODUCTS_FOLDER "${CMAKE_BINARY_DIR}/test-products/$<CONFIG>"
		COMPANY_NAME "Gearmulator" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE
		NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE
		PLUGIN_MANUFACTURER_CODE GmPv PLUGIN_CODE Tmpc FORMATS VST3
		PRODUCT_NAME "Gearmulator MIDI Program Probe")
	target_sources(mdProgramChangeProbe PRIVATE ../../../framework/tools/pluginTester/programChange/programChangeProbe.cpp)
	removeJuceDependencies(mdProgramChangeProbe)
	target_link_libraries(mdProgramChangeProbe PRIVATE juce_plugin_modules)
	target_compile_definitions(mdProgramChangeProbe PUBLIC
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_VST3_EMULATE_MIDI_PC_WITH_PROGRAMS=1)
	add_test(NAME mdVst3ProgramChangeTest COMMAND vst3ProgramChangeTest
		$<GENEX_EVAL:$<TARGET_PROPERTY:mdProgramChangeProbe_VST3,JUCE_PLUGIN_ARTEFACT_FILE>> --fixture)
	set_tests_properties(mdVst3ProgramChangeTest PROPERTIES LABELS "PluginTest;MIDI")
	juce_add_plugin(mdProgramChangeLegacyProbe
		PRODUCTS_FOLDER "${CMAKE_BINARY_DIR}/test-products/$<CONFIG>"
		COMPANY_NAME "Gearmulator" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE
		NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE
		PLUGIN_MANUFACTURER_CODE GmPv PLUGIN_CODE Tmpl FORMATS VST3
		PRODUCT_NAME "Gearmulator Legacy MIDI Program Probe")
	target_sources(mdProgramChangeLegacyProbe PRIVATE ../../../framework/tools/pluginTester/programChange/programChangeProbe.cpp)
	removeJuceDependencies(mdProgramChangeLegacyProbe)
	target_link_libraries(mdProgramChangeLegacyProbe PRIVATE juce_plugin_modules)
	target_compile_definitions(mdProgramChangeLegacyProbe PUBLIC JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_dependencies(mdProgramChangeProbe_VST3 mdProgramChangeLegacyProbe_VST3 vst3ProgramChangeTest)
	add_test(NAME mdVst3ProgramChangeOptOutTest COMMAND vst3ProgramChangeTest
		$<GENEX_EVAL:$<TARGET_PROPERTY:mdProgramChangeLegacyProbe_VST3,JUCE_PLUGIN_ARTEFACT_FILE>> --legacy)
	set_tests_properties(mdVst3ProgramChangeOptOutTest PROPERTIES LABELS "PluginTest;MIDI")
	# Check the shipping targets as well as the probes: a probe's independent
	# opt-in must not hide a missing definition on either production wrapper.
	foreach(plugin_target mdJucePlugin mmJucePlugin)
		# The deep JUCE sanitizer build disables shipping plugin formats.
		if(TARGET ${plugin_target}_VST3)
			add_test(NAME ${plugin_target}_VST3ProgramChangeTest COMMAND vst3ProgramChangeTest
				$<GENEX_EVAL:$<TARGET_PROPERTY:${plugin_target}_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>)
			set_tests_properties(${plugin_target}_VST3ProgramChangeTest PROPERTIES
				LABELS "PluginTest;MIDI"
				TIMEOUT 30
				ENVIRONMENT "GEARMULATOR_DATA_ROOT=${CMAKE_CURRENT_BINARY_DIR}/program-metadata/${plugin_target}")
		endif()
	endforeach()

	add_executable(mdSequencerModelTest
		mdSequencerModelTest.cpp mdSequencerModel.cpp mdMachineTable.cpp)
	target_link_libraries(mdSequencerModelTest PRIVATE mdLib)
	add_test(NAME mdSequencerModelTest COMMAND mdSequencerModelTest)
	set_tests_properties(mdSequencerModelTest PROPERTIES LABELS "UnitTest;RAM")
	set_property(TARGET mdSequencerModelTest PROPERTY FOLDER "Elektron/test")
	add_executable(mdLcdInteractionModelTest
		mdLcdInteractionModelTest.cpp mdLcdInteractionModel.cpp)
	target_link_libraries(mdLcdInteractionModelTest PRIVATE mdLib)
	add_test(NAME mdLcdInteractionModelTest COMMAND mdLcdInteractionModelTest)
	set_tests_properties(mdLcdInteractionModelTest PROPERTIES
		LABELS "UnitTest;LcdInteraction")
	set_property(TARGET mdLcdInteractionModelTest PROPERTY FOLDER "Elektron/test")
	add_executable(mmLcdEditPagesFirmwareTest
		mmLcdEditPagesFirmwareTest.cpp mdLcdInteractionModel.cpp)
	target_link_libraries(mmLcdEditPagesFirmwareTest PRIVATE mdLib)
	add_test(NAME mmLcdEditPagesFirmwareTest COMMAND mmLcdEditPagesFirmwareTest)
	set_tests_properties(mmLcdEditPagesFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest;Panel;LcdInteraction"
		SKIP_RETURN_CODE 77 TIMEOUT 180)
	set_property(TARGET mmLcdEditPagesFirmwareTest PROPERTY FOLDER "Elektron/test")
	set(MD_LCD_TEST_CORPUS_DIR "" CACHE PATH
		"Optional private MD/MM LCD screenshot corpus used by the exhaustive classifier replay")
	if(MD_LCD_TEST_CORPUS_DIR)
		add_executable(mdLcdInteractionCorpusTest
			mdLcdInteractionCorpusTest.cpp mdLcdInteractionModel.cpp)
		target_link_libraries(mdLcdInteractionCorpusTest PRIVATE mdLib)
		target_compile_definitions(mdLcdInteractionCorpusTest PRIVATE
			MD_LCD_TEST_CORPUS_DIR="${MD_LCD_TEST_CORPUS_DIR}")
		add_test(NAME mdLcdInteractionCorpusTest COMMAND mdLcdInteractionCorpusTest)
		set_tests_properties(mdLcdInteractionCorpusTest PROPERTIES
			LABELS "LcdInteraction;LocalCorpus")
		set_property(TARGET mdLcdInteractionCorpusTest PROPERTY FOLDER "Elektron/test")
	endif()

	add_executable(mdPanelMidiMapTest mdPanelMidiMapTest.cpp mdPanelMidiMap.cpp)
	target_link_libraries(mdPanelMidiMapTest PRIVATE mdLib)
	add_test(NAME mdPanelMidiMapTest COMMAND mdPanelMidiMapTest)
	set_tests_properties(mdPanelMidiMapTest PROPERTIES LABELS "UnitTest;Panel;MIDI")
	set_property(TARGET mdPanelMidiMapTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdComputerKeyboardTest mdComputerKeyboardTest.cpp mdComputerKeyboard.cpp)
	target_link_libraries(mdComputerKeyboardTest PRIVATE mdLib)
	add_test(NAME mdComputerKeyboardTest COMMAND mdComputerKeyboardTest)
	set_tests_properties(mdComputerKeyboardTest PROPERTIES LABELS "UnitTest;Panel;Keyboard")
	set_property(TARGET mdComputerKeyboardTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdPanelMidiControllerTest mdPanelMidiControllerTest.cpp
		mdPanelMidiController.cpp mdPanelMidiMap.cpp)
	target_link_libraries(mdPanelMidiControllerTest PRIVATE mdLib)
	add_test(NAME mdPanelMidiControllerTest COMMAND mdPanelMidiControllerTest)
	set_tests_properties(mdPanelMidiControllerTest PROPERTIES LABELS "UnitTest;Panel;MIDI")
	set_property(TARGET mdPanelMidiControllerTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdPanelMidiServiceTest mdPanelMidiServiceTest.cpp
		mdPanelMidiService.cpp mdPanelMidiDriver.cpp mdPanelMidiController.cpp mdPanelMidiMap.cpp)
	target_link_libraries(mdPanelMidiServiceTest PRIVATE mdLib juce_plugin_modules)
	target_compile_definitions(mdPanelMidiServiceTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdPanelMidiServiceTest COMMAND mdPanelMidiServiceTest)
	set_tests_properties(mdPanelMidiServiceTest PROPERTIES LABELS "UnitTest;Panel;MIDI" TIMEOUT 30)
	set_property(TARGET mdPanelMidiServiceTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdLcdEditorPointerTest mdLcdEditorPointerTest.cpp)
	target_include_directories(mdLcdEditorPointerTest PRIVATE
		"${CMAKE_SOURCE_DIR}/source" "${CMAKE_SOURCE_DIR}/source/elektron/md")
	target_link_libraries(mdLcdEditorPointerTest PRIVATE mdJucePlugin
		jucePluginEditorLib juceRmlUi juceUiLib juce_plugin_modules mdLib)
	add_test(NAME mdLcdEditorPointerTest COMMAND mdLcdEditorPointerTest)
	set_tests_properties(mdLcdEditorPointerTest PROPERTIES
		LABELS "IntegrationTest;LcdInteraction;PointerInput")
	set_property(TARGET mdLcdEditorPointerTest PROPERTY FOLDER "Elektron/test")

	# The sequencer strip in the real editor on the real firmware; each product links its own skin.
	foreach(product md mm)
		add_executable(${product}SequencerViewFirmwareTest mdSequencerViewFirmwareTest.cpp)
		if(product STREQUAL "mm")
			target_compile_definitions(mmSequencerViewFirmwareTest PRIVATE MD_SEQUENCER_TEST_MM=1)
		endif()
		target_include_directories(${product}SequencerViewFirmwareTest PRIVATE
			"${CMAKE_SOURCE_DIR}/source" "${CMAKE_SOURCE_DIR}/source/elektron/md")
		target_link_libraries(${product}SequencerViewFirmwareTest PRIVATE ${product}JucePlugin
			jucePluginEditorLib juceRmlUi juceUiLib juce_plugin_modules mdLib)
		add_test(NAME ${product}SequencerViewFirmwareTest COMMAND ${product}SequencerViewFirmwareTest)
		set_tests_properties(${product}SequencerViewFirmwareTest PROPERTIES
			LABELS "Integration;FirmwareTest;RAM;PointerInput" SKIP_RETURN_CODE 77 TIMEOUT 600)
		set_property(TARGET ${product}SequencerViewFirmwareTest PROPERTY FOLDER "Elektron/test")
	endforeach()

	add_executable(mmLcdEditorPointerTest mdLcdEditorPointerTest.cpp)
	target_compile_definitions(mmLcdEditorPointerTest PRIVATE MD_LCD_POINTER_TEST_MM=1)
	target_include_directories(mmLcdEditorPointerTest PRIVATE
		"${CMAKE_SOURCE_DIR}/source" "${CMAKE_SOURCE_DIR}/source/elektron/md")
	target_link_libraries(mmLcdEditorPointerTest PRIVATE mmJucePlugin
		jucePluginEditorLib juceRmlUi juceUiLib juce_plugin_modules mdLib)
	add_test(NAME mmLcdEditorPointerTest COMMAND mmLcdEditorPointerTest)
	set_tests_properties(mmLcdEditorPointerTest PROPERTIES
		LABELS "IntegrationTest;LcdInteraction;PointerInput")
	set_property(TARGET mmLcdEditorPointerTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdStandaloneRendererPolicyTest mdStandaloneRendererPolicyTest.cpp)
	add_test(NAME mdStandaloneRendererPolicyTest COMMAND mdStandaloneRendererPolicyTest)
	set_tests_properties(mdStandaloneRendererPolicyTest PROPERTIES
		LABELS "UnitTest;Rendering")
	set_property(TARGET mdStandaloneRendererPolicyTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdPanelRenderingTest mdPanelRenderingTest.cpp mdPixelPerfectPanel.cpp)
	target_link_libraries(mdPanelRenderingTest PRIVATE juceRmlUi juceUiLib juce_plugin_modules juce::juce_opengl)
	target_compile_definitions(mdPanelRenderingTest PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdPanelRenderingTest COMMAND mdPanelRenderingTest)
	set_tests_properties(mdPanelRenderingTest PROPERTIES LABELS "UnitTest;Rendering")
	set_property(TARGET mdPanelRenderingTest PROPERTY FOLDER "Elektron/test")

	juce_add_plugin(mdAudioProbePlugin
		PRODUCTS_FOLDER "${CMAKE_BINARY_DIR}/test-products/$<CONFIG>"
		COMPANY_NAME "Gearmulator"
		IS_SYNTH TRUE
		NEEDS_MIDI_INPUT TRUE
		NEEDS_MIDI_OUTPUT FALSE
		IS_MIDI_EFFECT FALSE
		COPY_PLUGIN_AFTER_BUILD FALSE
		PLUGIN_MANUFACTURER_CODE GmPv
		PLUGIN_CODE Taip
		FORMATS VST3
		PRODUCT_NAME "Gearmulator Audio I-O Probe")
	target_sources(mdAudioProbePlugin PRIVATE mdAudioProbePlugin.cpp)
	removeJuceDependencies(mdAudioProbePlugin)
	target_link_libraries(mdAudioProbePlugin PRIVATE
		jucePluginLib juce_plugin_modules synthLib)
	target_compile_definitions(mdAudioProbePlugin PUBLIC
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)

	add_executable(mdAudioIoLayoutTest mdAudioIoLayoutTest.cpp)
	# Exercise the portable measurement tools in the existing platform CI gate.
	add_dependencies(mdAudioIoLayoutTest latency_host mdLatencyFixture)
	target_link_libraries(mdAudioIoLayoutTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_compile_definitions(mdAudioIoLayoutTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
		JUCE_STANDALONE_PLUGIN_AUTO_OPEN_AUDIO_INPUT=0)
	set_property(TARGET mdAudioIoLayoutTest PROPERTY FOLDER "Elektron/test")
	add_test(NAME mdAudioIoLayoutTest COMMAND mdAudioIoLayoutTest)
	set_tests_properties(mdAudioIoLayoutTest PROPERTIES LABELS "UnitTest;AudioIo")

	foreach(plugin_target mdJucePlugin_VST3 mmJucePlugin_VST3)
		if(TARGET ${plugin_target} AND TARGET pluginTester)
			add_test(NAME ${plugin_target}AudioIoTest
				COMMAND $<TARGET_FILE:pluginTester> -verify-audio-buses
					-blocks 16 -plugin $<TARGET_FILE:${plugin_target}>)
			set_tests_properties(${plugin_target}AudioIoTest PROPERTIES
				LABELS "PluginTest;AudioIo")
		endif()
	endforeach()
	if(TARGET mdAudioProbePlugin_VST3 AND TARGET pluginTester)
		add_test(NAME mdAudioProbePluginVST3IdentityTest
			COMMAND $<TARGET_FILE:pluginTester> -verify-audio-identity
				-blocks 0 -samplerate 48000 -blocksize 64
				-plugin $<TARGET_FILE:mdAudioProbePlugin_VST3>)
		set_tests_properties(mdAudioProbePluginVST3IdentityTest PROPERTIES
			LABELS "PluginTest;AudioIo")
	endif()

	add_executable(mdFrontPanelPresentationTest mdFrontPanelPresentationTest.cpp)
	target_link_libraries(mdFrontPanelPresentationTest PRIVATE mdLib)
	add_test(NAME mdFrontPanelPresentationTests COMMAND mdFrontPanelPresentationTest)
	set_tests_properties(mdFrontPanelPresentationTests PROPERTIES LABELS "UnitTest")
	set_property(TARGET mdFrontPanelPresentationTest PROPERTY FOLDER "Elektron")

	add_executable(mdAutomationParameterTest mdAutomationParameterTest.cpp)
	target_link_libraries(mdAutomationParameterTest PRIVATE
		jucePluginLib mdLib juce_plugin_modules)
	target_compile_definitions(mdAutomationParameterTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
		MD_AUTOMATION_PARAMETER_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
	set_property(TARGET mdAutomationParameterTest PROPERTY FOLDER "Elektron/test")
	add_test(NAME mdAutomationParameterTest COMMAND mdAutomationParameterTest)

	function(add_md_automation_firmware_test TARGET_NAME SOURCE_FILE)
		add_executable(${TARGET_NAME} ${SOURCE_FILE} mdAutomationTestSupport.h)
		target_link_libraries(${TARGET_NAME} PRIVATE
			mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
			juce::juce_opengl)
		target_include_directories(${TARGET_NAME} PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/../../..)
		target_compile_definitions(${TARGET_NAME} PRIVATE
			JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
		set_property(TARGET ${TARGET_NAME} PROPERTY FOLDER "Elektron/test")
	endfunction()

	add_md_automation_firmware_test(mdSysexLifecycleTest mdSysexLifecycleTest.cpp)
	add_test(NAME mdSysexLifecycleTest COMMAND mdSysexLifecycleTest)
	set_tests_properties(mdSysexLifecycleTest PROPERTIES
		LABELS "Integration;FirmwareTest" SKIP_RETURN_CODE 77 TIMEOUT 600)

	add_md_automation_firmware_test(mdAutomationFirmwareTest
		mdAutomationFirmwareTest.cpp)
	add_test(NAME mdAutomationFirmwareTest COMMAND mdAutomationFirmwareTest)
	set_tests_properties(mdAutomationFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77)

	add_md_automation_firmware_test(mdKnobAutomationFirmwareTest
		mdKnobAutomationFirmwareTest.cpp)
	add_test(NAME mdKnobAutomationFirmwareTest COMMAND mdKnobAutomationFirmwareTest)
	set_tests_properties(mdKnobAutomationFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest" SKIP_RETURN_CODE 77 TIMEOUT 300)

	add_md_automation_firmware_test(mdPanelResetFirmwareTest
		mdPanelResetFirmwareTest.cpp)
	add_test(NAME mdPanelResetFirmwareTest COMMAND mdPanelResetFirmwareTest)
	set_tests_properties(mdPanelResetFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest;LcdInteraction" SKIP_RETURN_CODE 77 TIMEOUT 300)

	add_md_automation_firmware_test(mdProgramChangeFirmwareTest
		mdProgramChangeFirmwareTest.cpp)
	add_test(NAME mdProgramChangeFirmwareTest COMMAND mdProgramChangeFirmwareTest)
	set_tests_properties(mdProgramChangeFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest" SKIP_RETURN_CODE 77 TIMEOUT 300)

	add_md_automation_firmware_test(mdAutomationRobustnessTest
		mdAutomationRobustnessTest.cpp)
	add_test(NAME mdAutomationRobustnessTest COMMAND mdAutomationRobustnessTest)
	set_tests_properties(mdAutomationRobustnessTest PROPERTIES
		LABELS "Integration;FirmwareTest" SKIP_RETURN_CODE 77 TIMEOUT 300)
	add_test(NAME mdAutomationArchitectureTest COMMAND mdAutomationRobustnessTest
		--architecture-only)
	set_tests_properties(mdAutomationArchitectureTest PROPERTIES
		LABELS "Unit" TIMEOUT 60)

	add_md_automation_firmware_test(mdAutomationSoakTest
		mdAutomationSoakTest.cpp)
	add_test(NAME mdAutomationSoakTest COMMAND mdAutomationSoakTest
		--soak-writes=256 --multi-writes=128)
	set_tests_properties(mdAutomationSoakTest PROPERTIES
		LABELS "Integration;FirmwareTest" SKIP_RETURN_CODE 77 TIMEOUT 300)

	option(MD_AUTOMATION_REGISTER_FULL_SOAK_TEST
		"Register the full MD/MM automation soak with CTest" OFF)
	if(MD_AUTOMATION_REGISTER_FULL_SOAK_TEST)
		add_test(NAME mdAutomationFullSoakTest COMMAND mdAutomationSoakTest
			--soak-writes=8192 --multi-writes=2048)
		set_tests_properties(mdAutomationFullSoakTest PROPERTIES
			LABELS "Integration;FirmwareTest;Soak"
			SKIP_RETURN_CODE 77 TIMEOUT 900)
	endif()

	# Includes a genuinely cross-process ownership check (it re-launches itself).
	add_executable(mdStandalonePlusDrivePersistenceTest
		mdStandalonePlusDrivePersistenceTest.cpp)
	target_link_libraries(mdStandalonePlusDrivePersistenceTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules)
	target_include_directories(mdStandalonePlusDrivePersistenceTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdStandalonePlusDrivePersistenceTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	set_property(TARGET mdStandalonePlusDrivePersistenceTest PROPERTY FOLDER "Elektron/test")
	add_test(NAME mdStandalonePlusDrivePersistenceTest
		COMMAND mdStandalonePlusDrivePersistenceTest)
	set_tests_properties(mdStandalonePlusDrivePersistenceTest PROPERTIES
		LABELS "UnitTest" TIMEOUT 60)

	add_executable(mdProjectStateRestoreTest mdProjectStateRestoreTest.cpp)
	target_link_libraries(mdProjectStateRestoreTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdProjectStateRestoreTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdProjectStateRestoreTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	# Keep the restored-audio NaN/Inf checks effective in optimized test builds.
	if(MSVC)
		target_compile_options(mdProjectStateRestoreTest PRIVATE /fp:precise)
	else()
		target_compile_options(mdProjectStateRestoreTest PRIVATE -fno-fast-math)
	endif()
	add_test(NAME mdProjectStateRestoreTest COMMAND mdProjectStateRestoreTest)
	set_tests_properties(mdProjectStateRestoreTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77
		TIMEOUT 600)
	set_property(TARGET mdProjectStateRestoreTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdStartupMemoryTest mdStartupMemoryTest.cpp)
	target_link_libraries(mdStartupMemoryTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdStartupMemoryTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdStartupMemoryTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdStartupMemoryTest COMMAND mdStartupMemoryTest)
	set_tests_properties(mdStartupMemoryTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77
		TIMEOUT 600)
	set_property(TARGET mdStartupMemoryTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdPatternMidiTest mdPatternMidiTest.cpp)
	target_link_libraries(mdPatternMidiTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdPatternMidiTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdPatternMidiTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdPatternMidiTest COMMAND mdPatternMidiTest)
	set_tests_properties(mdPatternMidiTest PROPERTIES LABELS "UnitTest;RAM")
	set_property(TARGET mdPatternMidiTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdKitLibraryTest mdKitLibraryTest.cpp)
	target_link_libraries(mdKitLibraryTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdKitLibraryTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdKitLibraryTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdKitLibraryTest COMMAND mdKitLibraryTest)
	set_tests_properties(mdKitLibraryTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77
		TIMEOUT 600)
	set_property(TARGET mdKitLibraryTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdTempoSyncTest mdTempoSyncTest.cpp)
	target_link_libraries(mdTempoSyncTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdTempoSyncTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdTempoSyncTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdTempoSyncTest COMMAND mdTempoSyncTest)
	set_tests_properties(mdTempoSyncTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77
		TIMEOUT 600)
	set_property(TARGET mdTempoSyncTest PROPERTY FOLDER "Elektron/test")

	add_executable(mdPatternMidiFirmwareTest mdPatternMidiFirmwareTest.cpp mdPatternMidi.cpp)
	target_link_libraries(mdPatternMidiFirmwareTest PRIVATE
		mdJucePlugin jucePluginEditorLib mdLib juce_plugin_modules
		juce::juce_opengl)
	target_include_directories(mdPatternMidiFirmwareTest PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/../../..)
	target_compile_definitions(mdPatternMidiFirmwareTest PRIVATE
		JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
	add_test(NAME mdPatternMidiFirmwareTest COMMAND mdPatternMidiFirmwareTest)
	set_tests_properties(mdPatternMidiFirmwareTest PROPERTIES
		LABELS "Integration;FirmwareTest"
		SKIP_RETURN_CODE 77
		TIMEOUT 600)
	set_property(TARGET mdPatternMidiFirmwareTest PROPERTY FOLDER "Elektron/test")
endif()
