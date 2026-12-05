<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" name="Maze64" tilewidth="64" tileheight="64" tilecount="18" columns="6" spacing="0" margin="0">
 <image source="Maze64.png" width="384" height="192"/>
 <tile id="0" type="Floor"><properties><property name="name" value="Floor"/></properties></tile>
 <tile id="1" type="Wall"><properties><property name="name" value="Wall_Isolated"/><property name="connections" type="int" value="0"/></properties></tile>
 <tile id="2" type="Wall"><properties><property name="name" value="Wall_N"/><property name="connections" type="int" value="1"/></properties></tile>
 <tile id="3" type="Wall"><properties><property name="name" value="Wall_E"/><property name="connections" type="int" value="2"/></properties></tile>
 <tile id="4" type="Wall"><properties><property name="name" value="Wall_NE"/><property name="connections" type="int" value="3"/></properties></tile>
 <tile id="5" type="Wall"><properties><property name="name" value="Wall_S"/><property name="connections" type="int" value="4"/></properties></tile>
 <tile id="6" type="Wall"><properties><property name="name" value="Wall_NS"/><property name="connections" type="int" value="5"/></properties></tile>
 <tile id="7" type="Wall"><properties><property name="name" value="Wall_ES"/><property name="connections" type="int" value="6"/></properties></tile>
 <tile id="8" type="Wall"><properties><property name="name" value="Wall_NES"/><property name="connections" type="int" value="7"/></properties></tile>
 <tile id="9" type="Wall"><properties><property name="name" value="Wall_W"/><property name="connections" type="int" value="8"/></properties></tile>
 <tile id="10" type="Wall"><properties><property name="name" value="Wall_NW"/><property name="connections" type="int" value="9"/></properties></tile>
 <tile id="11" type="Wall"><properties><property name="name" value="Wall_EW"/><property name="connections" type="int" value="10"/></properties></tile>
 <tile id="12" type="Wall"><properties><property name="name" value="Wall_NEW"/><property name="connections" type="int" value="11"/></properties></tile>
 <tile id="13" type="Wall"><properties><property name="name" value="Wall_SW"/><property name="connections" type="int" value="12"/></properties></tile>
 <tile id="14" type="Wall"><properties><property name="name" value="Wall_NSW"/><property name="connections" type="int" value="13"/></properties></tile>
 <tile id="15" type="Wall"><properties><property name="name" value="Wall_ESW"/><property name="connections" type="int" value="14"/></properties></tile>
 <tile id="16" type="Wall"><properties><property name="name" value="Wall_NESW"/><property name="connections" type="int" value="15"/></properties></tile>
 <tile id="17" type="Floor"><properties><property name="name" value="Floor_Detail"/></properties></tile>
 <wangsets><wangset name="Wall connections" type="edge" tile="16"><wangcolor name="Wall" color="#9d9fa4" tile="16" probability="1"/>
   <wangtile tileid="1" wangid="0,0,0,0,0,0,0,0"/>
   <wangtile tileid="2" wangid="1,0,0,0,0,0,0,0"/>
   <wangtile tileid="3" wangid="0,0,1,0,0,0,0,0"/>
   <wangtile tileid="4" wangid="1,0,1,0,0,0,0,0"/>
   <wangtile tileid="5" wangid="0,0,0,0,1,0,0,0"/>
   <wangtile tileid="6" wangid="1,0,0,0,1,0,0,0"/>
   <wangtile tileid="7" wangid="0,0,1,0,1,0,0,0"/>
   <wangtile tileid="8" wangid="1,0,1,0,1,0,0,0"/>
   <wangtile tileid="9" wangid="0,0,0,0,0,0,1,0"/>
   <wangtile tileid="10" wangid="1,0,0,0,0,0,1,0"/>
   <wangtile tileid="11" wangid="0,0,1,0,0,0,1,0"/>
   <wangtile tileid="12" wangid="1,0,1,0,0,0,1,0"/>
   <wangtile tileid="13" wangid="0,0,0,0,1,0,1,0"/>
   <wangtile tileid="14" wangid="1,0,0,0,1,0,1,0"/>
   <wangtile tileid="15" wangid="0,0,1,0,1,0,1,0"/>
   <wangtile tileid="16" wangid="1,0,1,0,1,0,1,0"/>
 </wangset></wangsets>
</tileset>
