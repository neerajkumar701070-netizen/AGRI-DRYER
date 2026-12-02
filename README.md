# AGRI-DRYER
AgriDry is an IoT-based smart solar dryer designed to make agricultural drying easier, smarter, and more reliable. Using solar energy, sensors, and an adaptive algorithm, it automatically manages drying conditions, reduces post-harvest losses, and helps farmers achieve better product quality with less manual effort.


AgriDry – IoT-Based Smart Solar Dryer for Agriculture

**Making agricultural drying smarter, more sustainable, and accessible through solar energy, IoT, and intelligent automation.**

About the Project

AgriDry is an IoT-based Smart Solar Dryer developed to address one of the common challenges in agriculture: post-harvest losses caused by traditional drying methods.

Even today, many farmers depend on open-sun drying to preserve their harvested products. Although this method is simple, it comes with several challenges. Unpredictable weather, sudden rainfall, dust, insects, excessive heat, and uneven drying can affect the quality of agricultural produce. It also requires farmers to spend considerable time monitoring and managing the drying process.

We started AgriDry with a simple question:

**What if a solar dryer could understand the drying conditions and automatically adjust itself according to the needs of the agricultural product?**

That question became the foundation of this project.

Our Idea

AgriDry combines renewable solar energy, IoT technology, sensors, and an adaptive control algorithm to create a smarter approach to agricultural drying.

Unlike conventional dryers that operate at a fixed temperature or follow a predefined drying schedule, AgriDry is designed to dynamically manage its operating conditions based on real-time environmental data.

The system continuously monitors the conditions inside and outside the drying chamber and uses this information to regulate ventilation and heat management.

The objective is not simply to dry agricultural products faster, but to dry them under suitable conditions while maintaining product quality and reducing unnecessary energy consumption.

Initial Application – Coffee Bean Drying

Our initial implementation focuses on freshly harvested, unroasted coffee beans.

Coffee drying is an important stage in post-harvest processing because improper drying can affect storage stability and final product quality.

For our coffee-drying application, the system targets approximately **11.5% moisture content (wet basis)**, within the commonly accepted 10–12% safe storage range.

Rather than relying only on a fixed number of drying hours, our approach focuses on the required final moisture level and the changing drying conditions.

The platform is also being developed with the potential to support other agricultural products through suitable calibration and product-specific drying parameters.

##  How Does AgriDry Work?

1. **Product Loading:** Freshly harvested agricultural produce is placed inside the drying chamber.

2. **Initial Observation:** The system observes the initial environmental and drying conditions.

3. **Real-Time Monitoring:** Temperature and relative humidity sensors continuously collect data from inside and outside the dryer.

4. **Intelligent Processing:** The ESP8266 microcontroller processes the sensor readings using the adaptive control algorithm.

5. **Automatic Regulation:** Based on the algorithm's decisions, the system controls ventilation and heat management components to maintain suitable drying conditions.

6. **Drying Progress:** The system continuously responds to changing environmental conditions and adjusts its operation according to the drying stage.

7. **Target Moisture:** The objective is to achieve the required final moisture content while avoiding excessive heating and unnecessary drying.

## 🧠 What Makes AgriDry Different?

The key innovation behind AgriDry is its **adaptive drying approach**.

Traditional drying systems often depend on manual supervision, fixed operating conditions, or predefined time settings.

AgriDry aims to make the process more responsive by considering real-time environmental conditions and the changing requirements of the drying process.

Our approach focuses on:

- Adaptive temperature and humidity management.
- Automated ventilation control.
- Real-time environmental monitoring.
- Reduced dependence on manual supervision.
- Better control over drying conditions.
- Efficient utilization of solar energy.
- A modular design with potential for multiple agricultural applications.

 Technologies Used

| Component | Purpose |
| ESP8266 NodeMCU | Main control unit |(WE HAVE USED BOTH ESP8266 AND ESP32 S3)
| DHT11 / DHT22 sensors | Temperature and humidity monitoring |
| Solar energy system | Renewable energy source |
| Ventilation system | Air circulation and moisture removal |
| Heating management | Regulation of drying conditions |
| Control algorithm | Adaptive decision-making |

The hardware configuration may evolve as the project develops

Our Vision

We believe technology should not remain limited to large industries. It should reach the farmers who need it the most.

Our long-term vision is to develop an affordable, scalable, and intelligent drying platform that can support different agricultural products and help farmers reduce post-harvest losses.

AgriDry is our attempt to connect traditional agricultural practices with modern engineering. By combining renewable energy, embedded systems, and intelligent automation, we aim to contribute towards more sustainable and technology-driven agriculture.

We are not just building a solar dryer. We are working towards making agricultural drying smarter.

Future Scope

- IoT-based remote monitoring and data visualization.
- Improved moisture estimation and measurement.
- Product-specific adaptive drying algorithms.
- Automated drying completion detection.
- Cloud-based data storage and analytics.
- Expansion to different agricultural products.
- Improved energy efficiency and system scalability.


AgriDry – Turning sunlight into smarter agricultural solutions.

Built with innovation, engineering, and a vision for better agriculture.
