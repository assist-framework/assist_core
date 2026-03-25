<p>This page is generated automatically.</p><p>Here you can find all the components listed in the factory for the plugin <strong>assist_core</strong>.</p>

 + Data<\ref DataDatastd__cxx11basic_stringcharstdchar_traitscharstdallocatorchar>

 + Data<\ref DataDataassistcoreRigid3double>

 + Data<\ref DataDataassistcoreQuaterdouble>

 + Data<\ref DataDataassistcoreVec2unsignedint>

 + Data<\ref DataDataassistcoreVec2int>

 + Data<\ref DataDataassistcoreVec2float>

 + Data<\ref DataDataassistcoreVec2double>

 + Data<\ref DataDataassistcoreVec3unsignedint>

 + Data<\ref DataDataassistcoreVec3int>

 + Data<\ref DataDataassistcoreVec3float>

 + Data<\ref DataDataassistcoreVec3double>

 + Data<\ref DataDataassistcoreVec4unsignedint>

 + Data<\ref DataDataassistcoreVec4int>

 + Data<\ref DataDataassistcoreVec4float>

 + Data<\ref DataDataassistcoreVec4double>

 + Data<\ref DataDataassistcoreVec6float>

 + Data<\ref DataDataassistcoreVec6double>

 + Data<\ref DataDataassistcoreMat33double>

 + Data<\ref DataDataassistcoreMat44double>

 + Data<\ref DataDataassistcoreMat66double>

 + Data<\ref DataDatastdvectorassistcorefixed_arrayunsignedint3ulstdallocatorassistcorefixed_arrayunsignedint3ul>

 + Data<\ref DataDatastdvectorunsignedintstdallocatorunsignedint>

 + Data<\ref DataDatastdvectorintstdallocatorint>

 + Data<\ref DataDatastdvectorfloatstdallocatorfloat>

 + Data<\ref DataDatastdvectordoublestdallocatordouble>

 + Data<\ref DataDatastdvectorassistcoreVec2doublestdallocatorassistcoreVec2double>

 + Data<\ref DataDatastdvectorassistcoreVec3unsignedintstdallocatorassistcoreVec3unsignedint>

 + Data<\ref DataDatastdvectorassistcoreVec3intstdallocatorassistcoreVec3int>

 + Data<\ref DataDatastdvectorassistcoreVec3floatstdallocatorassistcoreVec3float>

 + Data<\ref DataDatastdvectorassistcoreVec3doublestdallocatorassistcoreVec3double>

 + Data<\ref DataDatastdvectorassistcoreVec6doublestdallocatorassistcoreVec6double>

 + Data<\ref DataDatastdvectorassistcoreVec6floatstdallocatorassistcoreVec6float>

 + Data<\ref DataDatastdvectorassistcoreVec4unsignedintstdallocatorassistcoreVec4unsignedint>

 + Data<\ref DataDatastdvectorassistcoreVec4doublestdallocatorassistcoreVec4double>

 + Data<\ref DataDatastdvectorassistcoreVec4intstdallocatorassistcoreVec4int>

 + Data<\ref DataDatastdvectorassistcoreVec2unsignedintstdallocatorassistcoreVec2unsignedint>

 + Data<\ref DataDatastdvectorassistcoreVec2intstdallocatorassistcoreVec2int>

 + Data<\ref DataDatastdvectorassistcoreRigid3doublestdallocatorassistcoreRigid3double>

 + Data<\ref DataDatastdvectorassistcoreRigid3floatstdallocatorassistcoreRigid3float>

 + Data<\ref DataDatastdvectorassistcoreRigidDeriv3doublestdallocatorassistcoreRigidDeriv3double>

 + Data<\ref DataDatastdvectorstdvectordoublestdallocatordoublestdallocatorstdvectordoublestdallocatordouble>

 + Data<\ref DataDatastdvectorstdvectorassistcoreVec3doublestdallocatorassistcoreVec3doublestdallocatorstdvectorassistcoreVec3doublestdallocatorassistcoreVec3double>

 + Data<\ref DataDataassistcoreFilename>

 + Data<\ref DataDataassistcoreTextFile>

 + \ref ComponentassistcoreFrequencySignal

 + \ref ComponentassistcoreRTScheduler

 + \ref ComponentassistcoreTypeConv

 + \ref ComponentassistcoreGroupNode


\defgroup Component Component


\defgroup Componentassist assist
\ingroup Component


\defgroup Componentassistcore assist::core
\ingroup Componentassist


\defgroup ComponentassistcoreFrequencySignal FrequencySignal
\ingroup Componentassistcore
<h2>Description:</h2>
<p>
**FrequencySignal** is a real-time component for tracking the elapsed time between events and updating frequency data for performance monitoring and analysis.

Tracks elapsed time between events and stores frequency data in real-time.
Used for performance analysis and monitoring event frequencies.
</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: 
**FrequencySignal** is a real-time component for tracking the elapsed time between events and updating frequency data for performance monitoring and analysis.

Tracks elapsed time between events and stores frequency data in real-time.
Used for performance analysis and monitoring event frequencies.
<ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnAnySignal</em>: {<strong>Input signal executing on OnAnySignal</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>frequency</b> : Stores the elapsed time between events for real-time analysis</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup ComponentassistcoreGroupNode GroupNode
\ingroup Componentassistcore
<h2>Description:</h2>
<p>Group node to structure the graph</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
</ul>
</details>


\defgroup ComponentassistcoreRTScheduler RTScheduler
\ingroup Componentassistcore
<h2>Description:</h2>
<p>**RTScheduler** is a real-time scheduler component for managing and executing periodic tasks.

        It ensures tasks are executed within specified time constraints, monitors performance, and emits events to notify connected components of scheduling updates.
        This makes it ideal for **time-critical applications** in areas like robotics and simulation.

        \image html rt.png "RTScheduler" width=20%</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>ellapsed</strong> (<em>double</em>): Desired elapsed time in milliseconds between updates</li></ul><h3>Output Signals:</h3><ul><li><strong>signal</strong>: Signal link for notifying scheduling events</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: **RTScheduler** is a real-time scheduler component for managing and executing periodic tasks.

        It ensures tasks are executed within specified time constraints, monitors performance, and emits events to notify connected components of scheduling updates.
        This makes it ideal for **time-critical applications** in areas like robotics and simulation.

        \image html rt.png "RTScheduler" width=20%</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>ellapsed</b> : Desired elapsed time in milliseconds between updates</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup ComponentassistcoreTypeConv TypeConv
\ingroup Componentassistcore
<h2>Description:</h2>
<p>* The `TypeConv` component performs data type conversion between two
                 * types registered in the `TypeConvFactory`. It dynamically checks
                 * compatibility between the input (`d_conv_in`) and the output (`d_conv_out`),
                 * then applies the appropriate conversion function. This mechanism enables
                 * seamless adaptation of data flows within the task graph.</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul><h3>Input Links:</h3><ul><li><strong>in</strong>: pin conversion in</li></ul><h3>Output Links:</h3><ul><li><strong>out</strong>: pin conversion out</li></ul><h3>InOutput Links:</h3><ul></ul><h2>Data List Input:</h2><ul></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: * The `TypeConv` component performs data type conversion between two
                 * types registered in the `TypeConvFactory`. It dynamically checks
                 * compatibility between the input (`d_conv_in`) and the output (`d_conv_out`),
                 * then applies the appropriate conversion function. This mechanism enables
                 * seamless adaptation of data flows within the task graph.<ul><li><strong>Requirements:</strong><ul><li><em>TaskRequirement_Connected</em>: {<strong>[in out ]</strong>}</li></ul></li></ul><ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnModification</em>: {<strong>[]</strong>}</li><li><em>TaskInput_OnTaskValidation</em>: {<strong>TaskInput_OnTaskValidation</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>in</b> : pin conversion in</li>
<li><b>out</b> : pin conversion out</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup Data Data


\defgroup DataDataassistcoreFilename Data<assist::core::Filename>
\ingroup Data
<h2>Description:</h2>
<p>File name representation</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreMat Data<assist::core::Mat>
\ingroup Data


\defgroup DataDataassistcoreMat33double <3, 3, double>
\ingroup DataDataassistcoreMat
<h2>Description:</h2>
<p>3x3 matrix of doubles for transformations</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreMat44double <4, 4, double>
\ingroup DataDataassistcoreMat
<h2>Description:</h2>
<p>4x4 matrix of doubles for transformations</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreMat66double <6, 6, double>
\ingroup DataDataassistcoreMat
<h2>Description:</h2>
<p>6x6 matrix of doubles for transformations</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreQuater Data<assist::core::Quater>
\ingroup Data


\defgroup DataDataassistcoreQuaterdouble <double>
\ingroup DataDataassistcoreQuater
<h2>Description:</h2>
<p>Quaternion representation in double precision</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreRigid Data<assist::core::Rigid>
\ingroup Data


\defgroup DataDataassistcoreRigid3double <3, double>
\ingroup DataDataassistcoreRigid
<h2>Description:</h2>
<p>3D coordinate for rigid body in double precision</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreTextFile Data<assist::core::TextFile>
\ingroup Data
<h2>Description:</h2>
<p>Text file representation for file content</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>filename</strong> (<em>assist::core::Filename</em>): file to load</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>filename</b> : file to load</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec Data<assist::core::Vec>
\ingroup Data


\defgroup DataDataassistcoreVec2double <2, double>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>2D vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec2float <2, float>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>2D vector of floats</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec2int <2, int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>2D vector of integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec2unsignedint <2, unsigned int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>2D vector of unsigned integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec3double <3, double>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>3D vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec3float <3, float>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>3D vector of floats</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec3int <3, int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>3D vector of integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec3unsignedint <3, unsigned int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>3D vector of unsigned integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec4double <4, double>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>4D vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec4float <4, float>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>4D vector of floats</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec4int <4, int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>4D vector of integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec4unsignedint <4, unsigned int>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>4D vector of unsigned integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec6double <6, double>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>6D vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDataassistcoreVec6float <6, float>
\ingroup DataDataassistcoreVec
<h2>Description:</h2>
<p>6D vector of floats</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastd__cxx11basic_string Data<std::__cxx11::basic_string>
\ingroup Data


\defgroup DataDatastd__cxx11basic_stringcharstdchar_traitscharstdallocatorchar <char, std::char_traits<char>, std::allocator<char> >
\ingroup DataDatastd__cxx11basic_string
<h2>Description:</h2>
<p>String data type for text</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get value of an object </li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Set value of an object </li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvector Data<std::vector>
\ingroup Data


\defgroup DataDatastdvectorassistcoreRigid3doublestdallocatorassistcoreRigid3double <assist::core::Rigid<3, double>, std::allocator<assist::core::Rigid<3, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D rigid body coordinates</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreRigid3floatstdallocatorassistcoreRigid3float <assist::core::Rigid<3, float>, std::allocator<assist::core::Rigid<3, float> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D rigid body coordinates in float precision</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreRigidDeriv3doublestdallocatorassistcoreRigidDeriv3double <assist::core::RigidDeriv<3, double>, std::allocator<assist::core::RigidDeriv<3, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D rigid body derivatives</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec2doublestdallocatorassistcoreVec2double <assist::core::Vec<2, double>, std::allocator<assist::core::Vec<2, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 2D double vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec2intstdallocatorassistcoreVec2int <assist::core::Vec<2, int>, std::allocator<assist::core::Vec<2, int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 2D integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec2unsignedintstdallocatorassistcoreVec2unsignedint <assist::core::Vec<2, unsigned int>, std::allocator<assist::core::Vec<2, unsigned int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 2D unsigned integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec3doublestdallocatorassistcoreVec3double <assist::core::Vec<3, double>, std::allocator<assist::core::Vec<3, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D double vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec3floatstdallocatorassistcoreVec3float <assist::core::Vec<3, float>, std::allocator<assist::core::Vec<3, float> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D float vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec3intstdallocatorassistcoreVec3int <assist::core::Vec<3, int>, std::allocator<assist::core::Vec<3, int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec3unsignedintstdallocatorassistcoreVec3unsignedint <assist::core::Vec<3, unsigned int>, std::allocator<assist::core::Vec<3, unsigned int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 3D unsigned integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec4doublestdallocatorassistcoreVec4double <assist::core::Vec<4, double>, std::allocator<assist::core::Vec<4, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 4D double vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec4intstdallocatorassistcoreVec4int <assist::core::Vec<4, int>, std::allocator<assist::core::Vec<4, int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 4D integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec4unsignedintstdallocatorassistcoreVec4unsignedint <assist::core::Vec<4, unsigned int>, std::allocator<assist::core::Vec<4, unsigned int> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 4D unsigned integer vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec6doublestdallocatorassistcoreVec6double <assist::core::Vec<6, double>, std::allocator<assist::core::Vec<6, double> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 6D double vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcoreVec6floatstdallocatorassistcoreVec6float <assist::core::Vec<6, float>, std::allocator<assist::core::Vec<6, float> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of 6D float vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorassistcorefixed_arrayunsignedint3ulstdallocatorassistcorefixed_arrayunsignedint3ul <assist::core::fixed_array<unsigned int, 3ul>, std::allocator<assist::core::fixed_array<unsigned int, 3ul> > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of fixed_array of 3 unsigned integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectordoublestdallocatordouble <double, std::allocator<double> >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorfloatstdallocatorfloat <float, std::allocator<float> >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of floats</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorintstdallocatorint <int, std::allocator<int> >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorstdvectorassistcoreVec3doublestdallocatorassistcoreVec3doublestdallocatorstdvectorassistcoreVec3doublestdallocatorassistcoreVec3double <std::vector<assist::core::Vec<3, double>, std::allocator<assist::core::Vec<3, double> > >, std::allocator<std::vector<assist::core::Vec<3, double>, std::allocator<assist::core::Vec<3, double> > > > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Nested vector of 3D double vectors</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorstdvectordoublestdallocatordoublestdallocatorstdvectordoublestdallocatordouble <std::vector<double, std::allocator<double> >, std::allocator<std::vector<double, std::allocator<double> > > >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Nested vector of doubles</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get the value of a vector of vectors</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


\defgroup DataDatastdvectorunsignedintstdallocatorunsignedint <unsigned int, std::allocator<unsigned int> >
\ingroup DataDatastdvector
<h2>Description:</h2>
<p>Vector of unsigned integers</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>connect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>disconnect(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Connect to a node</li>
<li><b>get_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>print(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
<li><b>set_value_str(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get an object from the graph</li>
</ul>
</details>


