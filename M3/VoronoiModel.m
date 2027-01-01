classdef VoronoiModel
    properties
        bbox            % [minx miny maxx maxy]
        points          % Nx2 seed points
        cells           % cell array of clipped polygons
        seed
    end
    
    methods
        function obj = VoronoiModel(bbox, seed)
            obj.bbox = bbox;
            if nargin > 1
                rng(seed);
                obj.seed = seed;
            end
        end
        
        function pts = sample_points_uniform(obj, n)
            minx = obj.bbox(1); miny = obj.bbox(2);
            maxx = obj.bbox(3); maxy = obj.bbox(4);
            
            xs = minx + (maxx - minx) * rand(n,1);
            ys = miny + (maxy - miny) * rand(n,1);
            pts = [xs ys];
        end
        
        function obj = fit(obj, pts)
            obj.points = pts;
            
            % Compute Voronoi diagram
            dt = delaunayTriangulation(pts);
            [V,R] = voronoiDiagram(dt);
            
            minx = obj.bbox(1); miny = obj.bbox(2);
            maxx = obj.bbox(3); maxy = obj.bbox(4);
            bboxPoly = polyshape([minx maxx maxx minx], ...
                                 [miny miny maxy maxy]);
            
            obj.cells = cell(size(R));
            
            for i = 1:length(R)
                region = R{i};
                
                % Skip infinite regions
                if any(region == 1)
                    continue
                end
                
                poly = polyshape(V(region,1), V(region,2));
                
                if isempty(poly.Vertices)
                    continue
                end
                
                % Clip to bounding box
                clipped = intersect(poly, bboxPoly);
                
                if ~isempty(clipped.Vertices)
                    obj.cells{i} = clipped;
                end
            end
        end
        
        function obj = relax(obj, iters)
            if nargin < 2
                iters = 2;
            end
            
            pts = obj.points;
            
            for k = 1:iters
                obj = obj.fit(pts);
                newPts = pts;
                
                for i = 1:length(obj.cells)
                    if isempty(obj.cells{i})
                        continue
                    end
                    [cx, cy] = centroid(obj.cells{i});
                    newPts(i,:) = [cx cy];
                end
                
                % Clip points into bbox
                minx = obj.bbox(1); miny = obj.bbox(2);
                maxx = obj.bbox(3); maxy = obj.bbox(4);
                
                newPts(:,1) = min(max(newPts(:,1), minx), maxx);
                newPts(:,2) = min(max(newPts(:,2), miny), maxy);
                
                pts = newPts;
            end
            
            obj = obj.fit(pts);
        end
        
        function plot(obj, showPoints)
            if nargin < 2
                showPoints = true;
            end
            
            clf; hold on;
            
            minx = obj.bbox(1); miny = obj.bbox(2);
            maxx = obj.bbox(3); maxy = obj.bbox(4);
            
            % Draw bounding box
            rectangle('Position',[minx miny maxx-minx maxy-miny], ...
                      'LineStyle','--');
            
            % Draw cells
            for i = 1:length(obj.cells)
                if ~isempty(obj.cells{i})
                    plot(obj.cells{i});
                end
            end
            
            % Draw points
            if showPoints
                scatter(obj.points(:,1), obj.points(:,2), 20, 'filled');
            end
            
            axis equal;
            xlim([minx maxx]);
            ylim([miny maxy]);
            title('Clipped Voronoi Diagram');
            hold off;
        end
    end
end