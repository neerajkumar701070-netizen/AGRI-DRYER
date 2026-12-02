# AgriDry project vision

AgriDry began as an IoT-based smart solar dryer intended to make agricultural drying easier,
more sustainable, and more reliable. Traditional open-sun drying can expose produce to
unpredictable weather, dust, insects, uneven heating, and substantial manual supervision.

The central research question is:

> What if a solar dryer could observe drying conditions and adjust its operation to suit
> the agricultural product, rather than following only fixed hours of drying?

The long-term objective is to combine renewable solar heat, chamber/ambient measurements,
responsive ventilation, and product-specific calibration to improve process control and
reduce unnecessary energy use. Reduced losses or improved quality must be demonstrated by
measurements; they are not verified results of this starter repository.

## Initial application: freshly harvested coffee

The initial research focus is unroasted coffee, with a proposed target near **11.5% moisture
content, wet basis**. The original README discussed a 10–12% target range. A suitable final
moisture level and safe storage conditions depend on the actual coffee, processing method,
measurement procedure, storage environment, and applicable requirements. These values are
research context, not a universal food-safety guarantee.

The current firmware measures (or simulates) **air** temperature/RH only. It cannot establish
bean moisture, storage stability, product quality, or automatic drying completion. Add and
validate an independent product-moisture measurement method before implementing a stopping
criterion. Do not convert air RH directly into a claimed bean-moisture percentage.

## Implemented foundation versus intended IoT system

The starter provides a local sensor/control foundation for ESP8266 and ESP32-S3, with serial
telemetry for development. Internet connectivity, remote visualization, secure cloud storage,
predictive algorithms, and multi-crop profiles remain planned work, described in the
[roadmap](../future/README.md). The long-term vision is an affordable and accessible tool for
farmers, developed through calibration, field trials, and careful safety engineering rather
than assumed performance claims.
