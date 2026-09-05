# Metro Station
147/2021 - Luka Nedeljković  
Metro Station - Ovo je scena inspirisana napuštenim, noćnim stanicama metroa. Ovde se nalazi peron sa nizom stubova, popločanim podom i plafonom, osvetljen toplim svetlom plafonskih lampi (Point svetla). Kada korisnik pokrene event lanac, Spot svetlo koje predstavlja far voza koji se približava iz tunela postaje sve jače, a plafonske lampe počinju da trepere,  simulirajući trenutak kada voz ulazi u stanicu. Korisnik se kreće kroz scenu tastaturom i mišem, a preko GUI panela može uživo da menja boju i intenzitet svetla.

## Controls
W -> move forward  
A -> move left  
S -> move backward  
D -> move right  
Mouse (movement) -> rotate camera view  
E -> triggers the event chain (train arrival)  
F2 -> opens/closes the GUI panel for lighting settings  
ESC -> exit the application

## Features
### Fundamental:
[+] Model with lighting  
[+] Two types of lighting with customizable colors and movement through GUI or ACTIONS  
[+] E ---AFTER 2.5s---Triggers---> TrainApproaching (spot light se pomera i pojačava) ---AFTER 2.5s---Triggers---> TrainArrived (plafonske lampe trepere) ---AFTER 3s---Triggers---> DoorsOpen (svetla se vraćaju na početno stanje)

### Group A:
[+] Bloom with the use of HDR  
[ ] Frame-buffers with post-processing  
[ ] Off-screen Anti-Aliasing  
[ ] Parallax Mapping

### Group B:
[ ] Deferred Shading  
[ ] Point Shadows  
[ ] SSAO

### Engine improvement:
[+] Fixed Assimp model loading to correctly apply node transformations (aiNode::mTransformation), which were previously being ignored.

## Models:
pod i plafon perona - (https://poly.pizza/m/6baBuVGcyD) 
plafonske lampe  - (https://poly.pizza/m/NNlnaiDJIh) 
stubovi perona - (https://poly.pizza/m/wLubNpOTX4)  
šine - (https://sketchfab.com/3d-models/railway-track-v2-e69527d263e14a94b239496c9e4dff9c)

## Textures

