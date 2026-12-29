## First session of coding 
Initialisation of the whole project, setup of the repo structure. Code is based on the different labs done in the CSU4405 module. Non functional yet.
## First render
Rendered a classic box with overlay menu and movement working as intended. Issues encountered : made a cool structure for the project but that made issues with local copies of some imporant variables -> not able to refresh the image as intended.
![first render](first_render.png)
## Second render
Added a skybox which follows the user, size to be adjusted. For the infinite part, idea is to recycle elements / environments when they escape the skybox the user is in (also allows to reduce how many things are rendered). 
![second render](second_render.png)
Movement includes wasd keys for forward, left, backwards and right respectively. To this seemless mouse input is availabe, sensitivity alongside movement speed is adjustable in the settings menu (open via B key).  
## Third render 
Added a function to determine if something is shown on the screen, if not it can be used to stop the rendering process of said object. Put a duck model in as well as a ground floor, used snow texture as a first idea. 
![third render](third_render.png)
## Fourth render
![fourth render close](fourth_render_close.png)
![fourth render far](fourth_render_far.png)
2 different views showing the light source (star) close and far, making the variation of luminosity visible.
Added bloom and shadows, issues with making them smooth.
## Fith render 
![fifth render](fifth_render.png)
Corrected light and shadows as well as bloom. 
Added fps and frame time trackers in the popup menu, note the calculation was not done the same way as lab 4.
## Sixth render 
Animations done, similar to lab 4, added a way to switch between character and skeleton in the code
![sixth render](sixth_render_character.png)
![skeleton render](sixth_render_skeleton.png) 
## Seventh render
Added SSAO
![ssao render](ssao_debug.png)
## Eith render
changed the floor into a planet
![planet](planet.png)
added procedural generation
![seventh render](seventh_render.png)
## Ninth render
Added raytracing and mirror reflections with soft shadowing
![ninth render](ninth_render.png)

## Last render
added iss model with shadows 
![iss](iss.png)