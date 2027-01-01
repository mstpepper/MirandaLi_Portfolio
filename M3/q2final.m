% initialize workspace and set directory
script_dir = fileparts(mfilename('fullpath'));

% move to script folder if found
if ~isempty(script_dir)
    cd(script_dir);
end

% set random seed for reproducibility
rng(2026); 

% print simulation header
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('m3 challenge 2026 - q2: monte carlo gambling simulation\n');
fprintf('%s\n', repmat('=', 1, 70));

% define base annual transition rates for the Markov chain
annual_base.non_to_casual         = 0.04;
annual_base.casual_to_non         = 0.15;
annual_base.casual_to_problem     = 0.02;
annual_base.problem_to_recovered  = 0.25;
annual_base.recovered_to_problem  = 0.25;

% generate matrix and verify steady state targets
base_t = build_transition_matrix(annual_base);
pi_ss = steady_state_check(base_t, 100000);

% output steady state results
fprintf('steady-state check (target: non~73%%, casual~22%%, problem~2%%, recovered~3%%):\n');
fprintf('  non=%.1f%%, casual=%.1f%%, problem=%.1f%%, recovered=%.1f%%\n', pi_ss(1)*100, pi_ss(2)*100, pi_ss(3)*100, pi_ss(4)*100);

% start main monte carlo simulation for 5000 people
fprintf('\n[1/4] running monte carlo simulation (n=5,000)...\n');
df = run_monte_carlo(5000, struct(), annual_base);

% setup to run specific demographic scenario simulations
fprintf('[2/4] running demographic scenario simulations (n=2,000 each)...\n');
scenarios = demographic_scenarios();

% preallocate cell array for scenario results
scenario_results = cell(size(scenarios, 1), 1);

% loop through each predefined scenario
for si = 1:size(scenarios, 1)
    % extract scenario parameters
    label = scenarios{si, 1};
    g     = scenarios{si, 2};
    a     = scenarios{si, 3};
    e     = scenarios{si, 4};
    inc   = scenarios{si, 5};
    
    % create fixed demographic struct
    fixed_demo = struct('gender', g, 'age_group', a, 'education', e);
    
    % run focused simulation for this demographic profile
    df_scen = run_monte_carlo(2000, fixed_demo, annual_base);
    
    % scale net outcomes based on assigned scenario income
    scen_net = df_scen.annual_net .* (inc ./ df_scen.annual_disposable_income);
    
    % store aggregated metrics in results cell
    scenario_results{si} = struct('label', label, 'gender', g, 'age_group', a, 'education', e, 'income', inc, 'mean_net', mean(scen_net), 'median_net', median(scen_net), 'pct_losing', sum(scen_net < 0) / length(scen_net) * 100, 'p5_net', prctile(scen_net, 5), 'p95_net', prctile(scen_net, 95));
end

% print general population header
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('overall population results\n');
fprintf('%s\n', repmat('=', 1, 70));

% isolate active gamblers from the population
gamblers_mask = df.days_gambling > 0;
gamblers = df(gamblers_mask, :);
n_total = height(df);

% print high level population counts
fprintf('total simulated:          %d\n', n_total);
fprintf('active gamblers:          %d (%.1f%%)\n', height(gamblers), height(gamblers)/n_total*100);
fprintf('ever in problem state:    %d (%.1f%%)\n', sum(df.days_problem > 0), mean(df.days_problem > 0)*100);

% print stats for active gamblers
fprintf('\namong active gamblers:\n');
fprintf('  mean annual net:        $%.2f\n', mean(gamblers.annual_net));
fprintf('  median annual net:      $%.2f\n', median(gamblers.annual_net));
fprintf('  %% who lost money:       %.1f%%\n', mean(gamblers.annual_net < 0)*100);
fprintf('  mean %% income as net:   %.2f%%\n', mean(gamblers.pct_income_net));
fprintf('  avg days gambling/yr:   %.0f\n', mean(gamblers.days_gambling));

% filter for heavy problem gamblers (>60 days)
prob_heavy_mask = df.days_problem > 60;
prob_heavy = df(prob_heavy_mask, :);

% output statistics for problem gamblers
fprintf('\nproblem-dominant gamblers (>60 days in problem state): n=%d\n', height(prob_heavy));
if height(prob_heavy) > 0
    fprintf('  mean annual net:        $%.2f\n', mean(prob_heavy.annual_net));
    fprintf('  mean %% income lost:     %.1f%%\n', mean(max(-prob_heavy.pct_income_net, 0)));
end

% assumed blended house edge
house_edge = 0.10; 

% print sub-group comparisons by gender
fprintf('\nby gender:\n');
for gi = 1:2
    genders = {'male', 'female'};
    g = genders{gi};
    
    % filter data by current gender
    sub_mask = strcmp(df.gender, g);
    sub = df(sub_mask, :);
    fprintf('  %s: mean=$%.0f, median=$%.0f, gambling days=%.0f\n', g, mean(sub.annual_net), median(sub.annual_net), mean(sub.days_gambling));
end

% print sub-group comparisons by age bracket
fprintf('\nby age group:\n');
age_groups = {'18-34', '35-49', '50-64', '65+'};
for ai = 1:4
    a = age_groups{ai};
    
    % filter data by current age group
    sub_mask = strcmp(df.age_group, a);
    sub = df(sub_mask, :);
    fprintf('  %s: mean=$%.0f, median=$%.0f, prob_days=%.1f\n', a, mean(sub.annual_net), median(sub.annual_net), mean(sub.days_problem));
end

% display full demographic scenario table header
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('demographic scenario results\n');
fprintf('%s\n', repmat('=', 1, 70));
fprintf('%-35s %8s %10s %11s %9s %9s %9s\n', 'profile', 'income', 'mean net', 'median net', '% losing', '5th pct', '95th pct');
fprintf('%s\n', repmat('-', 1, 95));

% loop and print each scenario computed results
for si = 1:length(scenario_results)
    s = scenario_results{si};
    fprintf('%-35s $%7.0f $%9.0f $%10.0f %8.1f%% $%8.0f $%8.0f\n', s.label, s.income, s.mean_net, s.median_net, s.pct_losing, s.p5_net, s.p95_net);
end

% check model scaling against real world aga wagers
implied_wagers = mean(gamblers.annual_net) / -house_edge * n_total;
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('calibration check\n');
fprintf('%s\n', repmat('=', 1, 70));

% output calibration comparisons
fprintf('implied total annual wagers (n=5000 scaled to 250m adults): ~$%.0fb\n', implied_wagers * 250e6 / n_total / 1e9);
fprintf('aga reported 2025 total wagers: ~$150b\n');

% execute the combined sensitivity analysis logic
fprintf('\n[3/4] running sensitivity analysis...\n');
section_3_7_sensitivity();

% start plot generation block
fprintf('\n[4/4] generating figures and saving outputs...\n');

% generate graphs
plot_results(df, scenario_results, house_edge);
plot_individual_trajectories(annual_base);
plot_demographic_diversity(annual_base);
plot_demographic_distributions(df);

% save simulation df to csv
writetable(df, 'q2_population_results.csv');

% convert scenario struct array to table and save
scen_tbl = struct2table([scenario_results{:}]);
writetable(scen_tbl, 'q2_scenario_results.csv');

fprintf('\nall outputs saved successfully.\n');

% --- helper functions ---

% convert annual probability into a daily transition probability
function p_daily = to_daily(p_annual)
    p_daily = 1.0 - (1.0 - p_annual)^(1.0 / 365.0);
end

% build a 4x4 daily markov transition matrix
function t_mat = build_transition_matrix(annual_rates)
    % extract individual daily rates
    n_c = to_daily(getfield_default(annual_rates, 'non_to_casual', 0));
    c_n = to_daily(getfield_default(annual_rates, 'casual_to_non', 0));
    c_p = to_daily(getfield_default(annual_rates, 'casual_to_problem', 0));
    p_r = to_daily(getfield_default(annual_rates, 'problem_to_recovered', 0));
    r_p = to_daily(getfield_default(annual_rates, 'recovered_to_problem', 0));
    
    % initialize empty matrix
    t_mat = zeros(4, 4);
    
    % row 1: non -> casual only
    t_mat(1, :) = [1 - n_c, n_c, 0, 0];
    
    % row 2: casual -> non or problem
    c_s = max(0, 1 - c_n - c_p);
    t_mat(2, :) = [c_n, c_s, c_p, 0];
    
    % row 3: problem -> recovered only
    p_s = max(0, 1 - p_r);
    t_mat(3, :) = [0, 0, p_s, p_r];
    
    % row 4: recovered -> problem only (relapse)
    r_s = max(0, 1 - r_p);
    t_mat(4, :) = [0, 0, r_p, r_s];
end

% fetch struct field with default fallback
function val = getfield_default(s, field, default)
    if isfield(s, field)
        val = s.(field);
    else
        val = default;
    end
end

% multiply matrix continuously to hit steady state distribution
function pi_ss = steady_state_check(t_mat, n_iter)
    % set initial distribution guess
    pi_ss = [0.73, 0.22, 0.02, 0.03];
    
    % apply markov transitions n times
    for i = 1:n_iter
        pi_ss = pi_ss * t_mat;
    end
end

% multiplier factors, refer to paper citations
function mults = get_demographic_mults()
    % male multipliers
    mults.gender.male.non_to_casual        = 2.0;
    mults.gender.male.casual_to_problem    = 1.8;
    mults.gender.male.problem_to_recovered = 0.85;
    
    % female serves as baseline
    mults.gender.female = struct(); 
    
    % age 18-34 multipliers
    mults.age.x18_34.non_to_casual        = 35/22;
    mults.age.x18_34.casual_to_problem    = 1.4;
    mults.age.x18_34.problem_to_recovered = 0.9;
    
    % age 35-49 multipliers
    mults.age.x35_49.non_to_casual        = 34/22;
    mults.age.x35_49.casual_to_problem    = 1.0;
    mults.age.x35_49.problem_to_recovered = 1.1;
    
    % age 50-64 multipliers
    mults.age.x50_64.non_to_casual        = 10/22;
    mults.age.x50_64.casual_to_problem    = 0.7;
    mults.age.x50_64.problem_to_recovered = 1.2;
    
    % age 65+ multipliers
    mults.age.x65_plus.non_to_casual        = 4/22;
    mults.age.x65_plus.casual_to_problem    = 0.5;
    mults.age.x65_plus.problem_to_recovered = 1.3;
    
    % education multipliers
    mults.education.no_college.casual_to_problem    = 1.3;
    mults.education.no_college.problem_to_recovered = 0.85;
    mults.education.bachelors_plus.casual_to_problem    = 0.75;
    mults.education.bachelors_plus.problem_to_recovered = 1.15;
end

% safe string mapper for age group struct fields
function age_field = age_to_field(age_group)
    switch age_group
        case '18-34',  age_field = 'x18_34';
        case '35-49',  age_field = 'x35_49';
        case '50-64',  age_field = 'x50_64';
        case '65+',    age_field = 'x65_plus';
        otherwise,     age_field = 'x18_34';
    end
end

% calculate the final combined multipliers for a given persona
function combined = get_combined_multipliers(gender, age_group, education)
    dm = get_demographic_mults();
    fields_to_combine = {'non_to_casual', 'casual_to_non', 'casual_to_problem', 'problem_to_recovered', 'recovered_to_problem'};
    combined = struct();
    
    % initialize base multipliers to 1.0
    for fi = 1:length(fields_to_combine)
        combined.(fields_to_combine{fi}) = 1.0;
    end
    
    % multiply in gender factors
    if isfield(dm.gender, gender)
        gender_mults = dm.gender.(gender);
        fnames = fieldnames(gender_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * gender_mults.(fnames{fi});
        end
    end
    
    % multiply in age factors
    age_field = age_to_field(age_group);
    if isfield(dm.age, age_field)
        age_mults = dm.age.(age_field);
        fnames = fieldnames(age_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * age_mults.(fnames{fi});
        end
    end
    
    % multiply in education factors
    if isfield(dm.education, education)
        edu_mults = dm.education.(education);
        fnames = fieldnames(edu_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * edu_mults.(fnames{fi});
        end
    end
end

% apply finalized multipliers to base transition rates
function adjusted = get_adjusted_rates(gender, age_group, education, annual_base)
    mults = get_combined_multipliers(gender, age_group, education);
    fnames = fieldnames(annual_base);
    adjusted = struct();
    
    % compute adjusted rate and cap maximum at 0.99
    for fi = 1:length(fnames)
        key = fnames{fi};
        mult_val = getfield_default(mults, key, 1.0);
        adjusted.(key) = min(annual_base.(key) * mult_val, 0.99); 
    end
end

% verify if a given day falls in the primary sports seasons
function peak = is_sports_peak(day_of_year)
    % treat days 182-212 as summer off-season
    peak = ~(day_of_year >= 182 && day_of_year <= 212);
end

% determine wager amount using lognormal distributions
function frac = sample_wager_fraction(state)
    switch state
        case 1
            frac = 0.0; return;
        case 2
            % casual bet size params
            mean_f = 0.016; cv = 0.80; 
        case 3
            % problem bet size params
            mean_f = 0.043; cv = 1.00; 
        case 4
            frac = 0.0; return;
        otherwise
            frac = 0.0; return;
    end
    
    % compute lognormal mu and sigma
    sigma2 = log(1 + cv^2);
    mu = log(mean_f) - sigma2 / 2;
    
    % draw wager fraction
    frac = exp(mu + sqrt(sigma2) * randn());
    
    % restrict maximum single session wager size to 60%
    frac = min(frac, 0.60); 
end

% determine the number of distinct bets placed in a session
function n_bets = sample_bets_per_session(state)
    if state == 2
        % casuals place 1 to 3 bets uniformly
        n_bets = randi([1, 3]);
    elseif state == 3
        % problem bettors have lognormal tail indicating loss-chasing
        prob_bets_mu    = 1.39;
        prob_bets_sigma = 0.60;
        n = exp(prob_bets_mu + prob_bets_sigma * randn());
        
        % round to int and cap max bets to 30
        n_bets = round(min(max(n, 1), 30));
    else
        % zero bets for non-gamblers and recovered
        n_bets = 0;
    end
end

% simulate aggregate win/loss for a single day
function outcome = daily_net_outcome(state, monthly_disposable_income, day_of_year)
    house_edge = 0.10;
    season_mult_casual = 0.4; 
    
    % assign baseline betting probabilities per state
    switch state
        case 1, base_freq = 0.000;
        case 2, base_freq = 0.142;
        case 3, base_freq = 0.714;
        case 4, base_freq = 0.000;
        otherwise, base_freq = 0.000;
    end
    
    % exit early if state dictates zero betting
    if base_freq == 0
        outcome = 0.0;
        return;
    end
    
    % apply seasonality drop to casual bettors only
    if state == 2 && ~is_sports_peak(day_of_year)
        base_freq = base_freq * season_mult_casual;
    end
    
    % roll random chance to bet today
    if rand() > base_freq
        outcome = 0.0;
        return;
    end
    
    % determine session wager scale based on income
    frac = sample_wager_fraction(state);
    session_wager = frac * monthly_disposable_income;
    
    % determine how many bets split that wager
    n_bets = sample_bets_per_session(state);
    if n_bets == 0
        outcome = 0.0;
        return;
    end
    
    % set win odds factoring in house edge
    win_prob = 0.5 - house_edge / 2;
    if state == 3
        % problem bettors suffer higher edge from parlays
        win_prob = 0.5 - 0.15 / 2; 
    end
    
    % divide money equally across bets
    per_bet = session_wager / n_bets;
    
    % resolve win/loss array
    wins = rand(1, n_bets) < win_prob;
    outcomes = zeros(1, n_bets);
    outcomes(wins)  =  per_bet;
    outcomes(~wins) = -per_bet;
    
    % return total net for the day
    outcome = sum(outcomes);
end

% map target demographics to their empirical initial state splits
function dist = initial_state_dist(gender, age_group)
    % build string key for easy lookups
    key = [gender '_' strrep(strrep(age_group, '-', '_'), '+', 'plus')];
    
    % retrieve casual prevalence per profile
    switch key
        case 'male_18_34',    casual_frac = 0.50;
        case 'male_35_49',    casual_frac = 0.48;
        case 'male_50_64',    casual_frac = 0.18;
        case 'male_65plus',   casual_frac = 0.07;
        case 'female_18_34',  casual_frac = 0.22;
        case 'female_35_49',  casual_frac = 0.21;
        case 'female_50_64',  casual_frac = 0.05;
        case 'female_65plus', casual_frac = 0.02;
        otherwise,            casual_frac = 0.22;
    end
    
    % apply risk multipliers to problem fraction
    if strcmp(gender, 'male')
        gender_mult = 2.0;
    else
        gender_mult = 1.0;
    end
    
    if ismember(age_group, {'18-34', '35-49'})
        age_mult = 1.4;
    else
        age_mult = 0.6;
    end
    
    % calculate final distributions ensuring bounds
    problem_frac = 0.02 * gender_mult * age_mult;
    problem_frac = min(problem_frac, casual_frac * 0.15);
    recovered_frac = 0.02;
    non_frac = max(0, 1.0 - casual_frac - problem_frac - recovered_frac);
    
    dist = [non_frac, casual_frac, problem_frac, recovered_frac];
end

% run a full 365 day trajectory loop for a single simulated user
function result = simulate_person(gender, age_group, education, annual_disposable_income, seed, n_days, annual_base)
    % stop-loss threshold budget for casual gamblers
    ent_budget_frac = 0.046; 
    
    if nargin < 6 || isempty(n_days)
        n_days = 365;
    end
    rng(seed);
    
    % calculate monthly income for scaling
    monthly_income = annual_disposable_income / 12.0;
    
    % fetch matrices and limits
    adj_rates = get_adjusted_rates(gender, age_group, education, annual_base);
    t_mat = build_transition_matrix(adj_rates);
    entertainment_budget = annual_disposable_income * ent_budget_frac;
    
    % randomly set starting state
    init_probs = initial_state_dist(gender, age_group);
    state = weighted_choice(1:4, init_probs);
    
    % preallocate
    states = zeros(1, n_days);
    daily_outcomes = zeros(1, n_days);
    cumulative_loss = 0.0;
    
    % simulate each day in the timeline
    for day = 1:n_days
        states(day) = state;
        daily_outcomes(day) = daily_net_outcome(state, monthly_income, mod(day - 1, 365) + 1);
        cumulative_loss = cumulative_loss + daily_outcomes(day);
        
        % force non-gambler state if casual exceeds entertainment budget
        if state == 2 && cumulative_loss < -entertainment_budget
            state = 1; 
        else
            % perform random walk through markov chain normally
            state = weighted_choice(1:4, t_mat(state, :)); 
        end
    end
    
    % aggregate and format final statistics into output
    result.states          = states;
    result.daily_outcomes  = daily_outcomes;
    result.annual_net      = sum(daily_outcomes);
    result.days_gambling   = sum(daily_outcomes ~= 0);
    result.days_casual     = sum(states == 2);
    result.days_problem    = sum(states == 3);
    result.days_recovered  = sum(states == 4);
    result.pct_income_net  = (sum(daily_outcomes) / annual_disposable_income) * 100;
    result.budget_exceeded = cumulative_loss < -entertainment_budget;
end

% internal utility to make weighted random state selections
function choice = weighted_choice(values, probs)
    probs = probs / sum(probs);
    cdf = cumsum(probs);
    r = rand();
    
    idx = find(cdf >= r, 1, 'first');
    if isempty(idx)
        idx = length(values);
    end
    
    choice = values(idx);
end

% run thousands of simulations and package into a datatable
function df = run_monte_carlo(n_people, fixed_demographics, annual_base)
    % define general population demographic probabilities
    gender_dist  = {'male', 'female'};
    gender_probs = [0.49, 0.51];
    age_dist   = {'18-34', '35-49', '50-64', '65+'};
    age_probs  = [0.28, 0.27, 0.25, 0.20];
    edu_dist   = {'no_college', 'bachelors_plus'};
    edu_probs  = [0.59, 0.41];
    
    % set baseline income averages and spreads
    income_mean = containers.Map({'18-34','35-49','50-64','65+'}, {22000, 38000, 42000, 26000});
    income_std  = containers.Map({'18-34','35-49','50-64','65+'}, {9000, 14000, 17000, 10000});
    
    rng(42);
    
    % preallocate output container arrays for speed
    genders    = cell(n_people, 1);
    age_groups = cell(n_people, 1);
    educations = cell(n_people, 1);
    incomes    = zeros(n_people, 1);
    annual_net_arr    = zeros(n_people, 1);
    days_gambling_arr = zeros(n_people, 1);
    days_casual_arr   = zeros(n_people, 1);
    days_problem_arr  = zeros(n_people, 1);
    pct_income_arr    = zeros(n_people, 1);
    
    % execute simulation across all desired individuals
    for i = 1:n_people
        
        % determine gender (fixed vs random)
        if isfield(fixed_demographics, 'gender') && ~isempty(fixed_demographics.gender)
            g = fixed_demographics.gender;
        else
            g = gender_dist{weighted_choice(1:2, gender_probs)};
        end
        
        % determine age group (fixed vs random)
        if isfield(fixed_demographics, 'age_group') && ~isempty(fixed_demographics.age_group)
            a = fixed_demographics.age_group;
        else
            a = age_dist{weighted_choice(1:4, age_probs)};
        end
        
        % determine education level (fixed vs random)
        if isfield(fixed_demographics, 'education') && ~isempty(fixed_demographics.education)
            e = fixed_demographics.education;
        else
            e = edu_dist{weighted_choice(1:2, edu_probs)};
        end
        
        % calculate final normalized income mapping
        m_inc = income_mean(a);
        s_inc = income_std(a);
        income = max(5000, m_inc + s_inc * randn());
        
        % run the year-long timeline
        result = simulate_person(g, a, e, income, i, 365, annual_base);
        
        % map values into arrays for datatable creation
        genders{i}           = g;
        age_groups{i}        = a;
        educations{i}        = e;
        incomes(i)           = income;
        annual_net_arr(i)    = result.annual_net;
        days_gambling_arr(i) = result.days_gambling;
        days_casual_arr(i)   = result.days_casual;
        days_problem_arr(i)  = result.days_problem;
        pct_income_arr(i)    = result.pct_income_net;
    end
    
    % assemble outputs into table object
    df = table(genders, age_groups, educations, incomes, annual_net_arr, days_gambling_arr, days_casual_arr, days_problem_arr, pct_income_arr, 'variablenames', {'gender', 'age_group', 'education', 'annual_disposable_income', 'annual_net', 'days_gambling', 'days_casual', 'days_problem', 'pct_income_net'});
end

% return specific demographic profile array configurations
function scenarios = demographic_scenarios()
    scenarios = { 'young male, no college', 'male', '18-34', 'no_college', 18000; 'young male, college', 'male', '18-34', 'bachelors_plus',28000; 'middle-aged male, no college', 'male', '35-49', 'no_college', 30000; 'middle-aged male, college', 'male', '35-49', 'bachelors_plus',46000; 'young female, no college', 'female', '18-34', 'no_college', 16000; 'young female, college', 'female', '18-34', 'bachelors_plus',26000; 'older male, no college', 'male', '50-64', 'no_college', 32000; 'older female, college', 'female', '50-64', 'bachelors_plus',40000; 'senior male', 'male', '65+', 'no_college', 22000; 'senior female', 'female', '65+', 'bachelors_plus',24000};
end

% draw series of bankroll line graphs
function plot_individual_trajectories(annual_base)
    % specify timeline colors
    state_colors = {[0.584 0.647 0.651], [0.204 0.596 0.859], [0.906 0.298 0.235], [0.180 0.800 0.443]};
    state_labels = {'non-gambler', 'casual', 'problem', 'recovered'};
    fprintf('generating 10 individual trajectory figures (30 individuals total)...\n');
    
    % raw settings
    figures_config = { {'young male, no college ($18k/yr)', 'male', '18-34', 'no_college', 18000, 1, 0; 'mid-age female, college ($40k/yr)', 'female', '35-49', 'bachelors_plus', 40000, 2, 0; 'young male, college ($35k/yr)', 'male', '18-34', 'bachelors_plus', 35000, 3, 0}; {'young female, no college ($16k/yr)', 'female', '18-34', 'no_college', 16000, 4, 0; 'mid-age male, no college ($34k/yr)', 'male', '35-49', 'no_college', 34000, 5, 0; 'mid-age male, college ($46k/yr)', 'male', '35-49', 'bachelors_plus', 46000, 7, 0}; {'mid-age male, college ($42k/yr)', 'male', '35-49', 'bachelors_plus', 42000, 6, 0; 'older male, no college ($32k/yr)', 'male', '50-64', 'no_college', 32000, 8, 0; 'young female, college ($26k/yr)', 'female', '18-34', 'bachelors_plus', 26000, 1, 10000}; {'young male, no college ($20k/yr)', 'male', '18-34', 'no_college', 20000, 9, 0; 'mid-age female, no college ($28k/yr)', 'female', '35-49', 'no_college', 28000, 2, 10000; 'young male, college ($30k/yr)', 'male', '18-34', 'bachelors_plus', 30000, 5, 10000}; {'mid-age male, no college ($34k/yr)', 'male', '35-49', 'no_college', 34000, 10, 0; 'older female, college ($40k/yr)', 'female', '50-64', 'bachelors_plus', 40000, 3, 10000; 'young female, no college ($18k/yr)', 'female', '18-34', 'no_college', 18000, 6, 10000}; {'senior female, no college ($20k/yr)', 'female', '65+', 'no_college', 20000, 4, 10000; 'older male, college ($45k/yr)', 'male', '50-64', 'bachelors_plus', 45000, 1, 20000; 'young male, no college ($22k/yr)', 'male', '18-34', 'no_college', 22000, 2, 20000}; {'mid-age male, college ($48k/yr)', 'male', '35-49', 'bachelors_plus', 48000, 7, 10000; 'mid-age male, no college ($26k/yr)', 'male', '35-49', 'no_college', 26000, 1, 30000; 'senior female, college ($28k/yr)', 'female', '65+', 'bachelors_plus', 28000, 8, 10000}; {'young female, college ($28k/yr)', 'female', '18-34', 'bachelors_plus', 28000, 4, 20000; 'young male, no college ($16k/yr)', 'male', '18-34', 'no_college', 16000, 9, 10000; 'mid-age female, no college ($24k/yr)', 'female', '50-64', 'no_college', 24000, 5, 20000}; {'older male, no college ($28k/yr)', 'male', '50-64', 'no_college', 28000, 3, 20000; 'mid-age female, college ($50k/yr)', 'female', '35-49', 'bachelors_plus', 50000, 6, 20000; 'senior male, college ($30k/yr)', 'male', '65+', 'bachelors_plus', 30000, 4, 30000}; {'young female, no college ($14k/yr)', 'female', '18-34', 'no_college', 14000, 10, 10000; 'older male, college ($42k/yr)', 'male', '50-64', 'bachelors_plus', 42000, 2, 30000; 'mid-age female, no college ($22k/yr)', 'female', '35-49', 'no_college', 22000, 1, 40000}};
    
    for fig_idx = 1:10
        % white background
        fig = figure('position', [100 100 1000 1200], 'color', 'w');
        personas_config = figures_config{fig_idx};
        
        % loop subplots for three people per graphic
        for pi = 1:3
            label      = personas_config{pi, 1};
            gender     = personas_config{pi, 2};
            age        = personas_config{pi, 3};
            edu        = personas_config{pi, 4};
            income     = personas_config{pi, 5};
            cond_id    = personas_config{pi, 6};
            seed_off   = personas_config{pi, 7};
            
          
            data = find_dynamic_persona(gender, age, edu, income, cond_id, seed_off, 10000, annual_base);
            states     = data.states;
            daily_net  = data.daily_outcomes;
            
            % process bankroll changes over the year
            cumulative_net = cumsum(daily_net);
            days = 1:365;
            
            ax = subplot(3, 1, pi);
            hold on;
            
            %  draw color blocks behind bankroll trajectory mapping state
            for day = 1:365
                patch([day-1 day day day-1], [min(cumulative_net)-abs(min(cumulative_net))*0.5 min(cumulative_net)-abs(min(cumulative_net))*0.5 max(cumulative_net)+abs(max(cumulative_net))*0.5 max(cumulative_net)+abs(max(cumulative_net))*0.5], state_colors{states(day)}, 'facealpha', 0.15, 'edgecolor', 'none');
            end
            
            % plot actual outcome line
            plot(days, cumulative_net, 'color', [0.557 0.267 0.678], 'linewidth', 2);
            yline(0, '--k', 'linewidth', 1);
            xlim([0 365]);
            
            % style axis layout
            ylabel('cumulative net gain/loss ($)', 'fontweight', 'bold');
            title(sprintf('financial impact: %s (final: $%.0f)', label, cumulative_net(end)), 'fontsize', 11);
            set(ax, 'color', 'w');
            
            % restrict x label to bottom plot
            if pi == 3
                xlabel('day of year');
            end
            
            % bind legend generation cleanly
            if pi == 2
                h = zeros(4, 1);
                for si = 1:4
                    h(si) = patch(NaN, NaN, state_colors{si}, 'facealpha', 0.5);
                end
                legend(h, state_labels, 'location', 'eastoutside', 'fontsize', 10);
            end
            hold off;
        end
        
        % configure master figure layout and title
        sgtitle(sprintf('longitudinal tracking: 365-day trajectories of individual gamblers\n(set %d of 10)', fig_idx), 'fontsize', 15, 'fontweight', 'bold');
        filename = sprintf('q2_individual_trajectories_%02d.png', fig_idx);
        exportgraphics(fig, filename, 'resolution', 150);
        close(fig);
    end
end

% iterate simulations to extract specifically mandated event pathways
function data = find_dynamic_persona(gender, age_group, education, income, condition_id, seed_offset, max_attempts, annual_base)
    for seed = seed_offset:(seed_offset + max_attempts - 1)
        data = simulate_person(gender, age_group, education, income, seed, 365, annual_base);
        % if timeline fits pattern requirements, return
        if check_condition(data.states, condition_id)
            return;
        end
    end
    % fallback timeline if loop expires without matching pattern
    data = simulate_person(gender, age_group, education, income, seed_offset, 365, annual_base);
end

% filter logic identifying distinct transition events
function ok = check_condition(states, condition_id)
    ok = false;
    switch condition_id
        case 1
            ok = (states(1) == 2) && (sum(states == 3) > 30);
        case 2
            ok = (sum(states == 3) > 30) && (states(end) == 4);
        case 3
            ok = (states(1) == 2) && (states(end) == 1) && (sum(states == 1) > 60);
        case 4
            ok = (states(1) == 1) && (sum(states == 2) > 30);
        case 5
            for i = 1:length(states)-1
                if states(i) == 4 && states(i+1) == 3
                    ok = true;
                    return;
                end
            end
        case 6
            if ~any(states == 3) || ~any(states == 4)
                ok = false; return;
            end
            first_p = find(states == 3, 1, 'first');
            first_r = find(states == 4, 1, 'first');
            ok = (states(1) == 2) && (first_p < first_r);
        case 7
            ok = sum(states == 2) > 300;
        case 8
            ok = (states(1) == 1) && any(states == 2) && (states(end) == 1);
        case 9
            ok = sum(states == 3) > 200;
        case 10
            transitions = 0;
            for i = 1:length(states)-1
                if (states(i) == 3 && states(i+1) == 4) || (states(i) == 4 && states(i+1) == 3)
                    transitions = transitions + 1;
                end
            end
            ok = transitions >= 2;
    end
end

% compile main summary
function plot_results(df, scenario_results, house_edge)
    % format white base layout matrix
    fig = figure('position', [50 50 1800 1400], 'color', 'w');
    
    % block 1: aggregate distribution histogram mapping all players
    subplot(3, 3, [1 2]);
    gamblers_mask = df.days_gambling > 0;
    net = df.annual_net(gamblers_mask);
    histogram(net, 80, 'facecolor', [0.204 0.596 0.859], 'facealpha', 0.75, 'edgecolor', 'w', 'linewidth', 0.5);
    
    hold on;
    xline(median(net), 'r--', 'linewidth', 2, 'displayname', sprintf('median: $%.0f', median(net)));
    xline(mean(net), '--', 'color', [1 0.647 0], 'linewidth', 2, 'displayname', sprintf('mean: $%.0f', mean(net)));
    xline(0, 'k-', 'linewidth', 1.5, 'displayname', 'break-even');
    
    xlabel('annual net gain / loss ($)', 'fontsize', 11);
    ylabel('count', 'fontsize', 11);
    title('distribution of annual net outcomes (active gamblers only)', 'fontsize', 12, 'fontweight', 'bold');
    legend('location', 'best', 'fontsize', 10);
    set(gca, 'color', 'w');
    
    % inject total loss ratio over histogram
    pct_loss = mean(net < 0) * 100;
    text(0.98, 0.92, sprintf('%.0f%% lost money', pct_loss), 'units', 'normalized', 'horizontalalignment', 'right', 'fontsize', 11, 'color', [0.753 0.224 0.169], 'fontweight', 'bold');
    hold off;
    
    % block 2: win/loss magnitude pie chart
    subplot(3, 3, 3);
    bins = [sum(net > 200), sum(net > 0 & net <= 200), sum(net >= -200 & net <= 0), sum(net < -200 & net >= -1000), sum(net < -1000)];
    pie_labels = {'win >$200', 'win $0-200', 'loss $0-200', 'loss $200-1k', 'loss >$1k'};
    colors_pie = {[0.153 0.682 0.376], [0.510 0.878 0.667], [0.953 0.612 0.071], [0.906 0.298 0.235], [0.482 0.141 0.110]};
    p = pie(bins);
    
    % pie colors
    colormap_pie = cell2mat(colors_pie');
    for ci = 1:length(bins)
        p(2*ci - 1).FaceColor = colormap_pie(ci, :);
    end
    title({'outcome', 'categories'}, 'fontsize', 11, 'fontweight', 'bold');
    
    % block 3: gender contrast boxplots
    subplot(3, 3, 4);
    male_net = df.annual_net(strcmp(df.gender, 'male'));
    fem_net  = df.annual_net(strcmp(df.gender, 'female'));
    custom_boxplot([male_net; fem_net], [ones(length(male_net),1); 2*ones(length(fem_net),1)], {'male', 'female'});
    
    hold on;
    yline(0, '--k', 'linewidth', 1);
    ylabel('annual net ($)');
    title('net by gender', 'fontweight', 'bold');
    set(gca, 'color', 'w');
    
    % embed average markers
    text(1, mean(male_net), sprintf('\\mu=$%.0f', mean(male_net)), 'horizontalalignment', 'center', 'verticalalignment', 'bottom', 'fontsize', 8, 'color', [0 0 0.502]);
    text(2, mean(fem_net), sprintf('\\mu=$%.0f', mean(fem_net)), 'horizontalalignment', 'center', 'verticalalignment', 'bottom', 'fontsize', 8, 'color', [0 0 0.502]);
    hold off;
    
    % block 4: chronological age progression block
    subplot(3, 3, 5);
    age_order = {'18-34', '35-49', '50-64', '65+'};
    all_age_net = [];
    all_age_grp = [];
    
    % slice net subsets iteratively 
    for ai = 1:4
        sub_net = df.annual_net(strcmp(df.age_group, age_order{ai}));
        all_age_net = [all_age_net; sub_net]; 
        all_age_grp = [all_age_grp; ai * ones(length(sub_net), 1)]; 
    end
    custom_boxplot(all_age_net, all_age_grp, age_order);
    
    hold on;
    yline(0, '--k', 'linewidth', 1);
    ylabel('annual net ($)');
    title('net by age group', 'fontweight', 'bold');
    set(gca, 'color', 'w');
    hold off;
    
    % block 5: behavior type comparisons grouping casuals against problems
    subplot(3, 3, 6);
    prob_g_mask   = df.days_problem > 60;
    casual_g_mask = (df.days_problem <= 30) & (df.days_gambling > 0);
    
    % collect raw metrics and bound severe outliers for clean display
    data_all    = min(max(df.pct_income_net(gamblers_mask), -40), 40);
    data_casual = min(max(df.pct_income_net(casual_g_mask), -40), 40);
    data_prob   = min(max(df.pct_income_net(prob_g_mask), -40), 40);
    
    all_data5 = [data_all; data_casual; data_prob];
    grp5 = [ones(length(data_all),1); 2*ones(length(data_casual),1); 3*ones(length(data_prob),1)];
    custom_boxplot(all_data5, grp5, {'all gamblers', 'casual dom.', 'problem dom.'});
    
    hold on;
    yline(0, '--k', 'linewidth', 1);
    ylabel('net as % of disposable income');
    title({'income impact', 'by gambler type'}, 'fontweight', 'bold');
    set(gca, 'color', 'w');
    hold off;
    
    % block 6: specific scenario mean versus median bars
    subplot(3, 3, [7 8]);
    n_scen = length(scenario_results);
    labels_s  = cell(1, n_scen);
    means_s   = zeros(1, n_scen);
    medians_s = zeros(1, n_scen);
    
    % aggregate individual profile results
    for si = 1:n_scen
        labels_s{si}  = scenario_results{si}.label;
        means_s(si)   = scenario_results{si}.mean_net;
        medians_s(si) = scenario_results{si}.median_net;
    end
    
    x = 1:n_scen;
    w = 0.38;
    hold on;
    
    % plot bars symmetrically
    bar(x - w/2, means_s, w, 'facecolor', [0.204 0.596 0.859], 'facealpha', 0.8, 'displayname', 'mean');
    bar(x + w/2, medians_s, w, 'facecolor', [0.906 0.298 0.235], 'facealpha', 0.8, 'displayname', 'median');
    yline(0, 'k-', 'linewidth', 1.2);
    
    set(gca, 'xtick', x, 'xticklabel', labels_s, 'xticklabelrotation', 35, 'fontsize', 8.5);
    ylabel('annual net ($)');
    title('demographic scenario comparison - mean & median annual net', 'fontweight', 'bold');
    legend('location', 'best');
    set(gca, 'color', 'w');
    
    % float numeric outputs above specific bar limits
    for bi = 1:n_scen
        text(x(bi) - w/2, means_s(bi) + sign(means_s(bi))*15, sprintf('$%.0f', means_s(bi)), 'horizontalalignment', 'center', 'verticalalignment', 'bottom', 'fontsize', 7);
    end
    hold off;
    
    % block 7: text summary report embedded directly on image
    subplot(3, 3, 9);
    axis off;
    all_gamblers = df(df.days_gambling > 0, :);
    prob_h = df(df.days_problem > 60, :);
    
    % raw diagnostic readout lines
    summary_lines = { '---- key findings ----', '', sprintf('population (n=%d)', height(df)), sprintf('  active gamblers: %.1f%%', height(all_gamblers)/height(df)*100), sprintf('  ever problem state: %.1f%%', mean(df.days_problem>0)*100), '', 'all active gamblers', sprintf('  mean annual net: $%.0f', mean(all_gamblers.annual_net)), sprintf('  median annual net: $%.0f', median(all_gamblers.annual_net)), sprintf('  %% who lost money: %.0f%%', mean(all_gamblers.annual_net<0)*100), sprintf('  avg days gambling/yr: %.0f', mean(all_gamblers.days_gambling)), '', sprintf('problem-dominant (>60 days)'), sprintf('  n: %d', height(prob_h)), sprintf('  mean annual net: $%.0f', mean(prob_h.annual_net)), sprintf('  mean %% income lost: %.1f%%', mean(max(-prob_h.pct_income_net, 0))), '', 'calibration check', '  implied annual wagers:', sprintf('  ~ $%.1fb', mean(all_gamblers.annual_net) / -house_edge * height(df) / 1e9), '  (aga reported: ~$150b in 2025)'};
    text(0.05, 0.97, strjoin(summary_lines, '\n'), 'units', 'normalized', 'verticalalignment', 'top', 'fontname', 'fixedwidth', 'fontsize', 9, 'backgroundcolor', 'w', 'edgecolor', [0.741 0.765 0.780], 'margin', 8);
    
    % style master figure layout and push render
    sgtitle({'m3 challenge 2026 - q2: monte carlo simulation of online sports gambling', 'annual financial impact (n = 5,000 simulated individuals)'}, 'fontsize', 15, 'fontweight', 'bold');
    exportgraphics(fig, 'q2_gambling_simulation.png', 'resolution', 150);
    close(fig);
end

% display group timelines
function plot_demographic_diversity(annual_base)
    % map generalized profile setups
    profiles = { 'young male, no college', 'male', '18-34', 'no_college', 18000; 'middle-aged male, college', 'male', '35-49', 'bachelors_plus', 46000; 'young female, college', 'female', '18-34', 'bachelors_plus', 26000; 'senior female', 'female', '65+', 'no_college', 24000};
    state_colors = {[0.584 0.647 0.651], [0.204 0.596 0.859], [0.906 0.298 0.235], [0.180 0.800 0.443]};
    state_labels = {'non-gambler', 'casual', 'problem', 'recovered'};
    
    % setup canvas base
    fig = figure('position', [100 100 1400 1000], 'color', 'w');
    for idx = 1:4
        % process each specified user config
        label  = profiles{idx, 1};
        gender = profiles{idx, 2};
        age    = profiles{idx, 3};
        edu    = profiles{idx, 4};
        income = profiles{idx, 5};
        
        data = simulate_person(gender, age, edu, income, (idx-1)*7, 365, annual_base);
        states = data.states;
        daily_net = data.daily_outcomes;
        cumulative_net = cumsum(daily_net);
        days = 1:365;
        
        ax = subplot(2, 2, idx);
        hold on;
        
        % paint background tracking arrays dynamically per loop index
        for day = 1:365
            y_lo = min(cumulative_net) - abs(min(cumulative_net))*0.5;
            y_hi = max(cumulative_net) + abs(max(cumulative_net))*0.5;
            if y_lo == y_hi
                y_lo = -100; y_hi = 100;
            end
            patch([day-1 day day day-1], [y_lo y_lo y_hi y_hi], state_colors{states(day)}, 'facealpha', 0.15, 'edgecolor', 'none');
        end
        
        % lay the actual net progression path
        plot(days, cumulative_net, 'color', [0.557 0.267 0.678], 'linewidth', 2);
        yline(0, '--k', 'linewidth', 1);
        xlim([0 365]);
        
        % label sub elements
        ylabel('cumulative net ($)', 'fontsize', 9);
        title(sprintf('%s\n(final: $%.0f)', label, cumulative_net(end)), 'fontsize', 10, 'fontweight', 'bold');
        set(ax, 'color', 'w');
        
        % clean x axis duplication
        if idx >= 3
            xlabel('day of year');
        end
        hold off;
    end
    
    % implement global visual legend mapping
    h = zeros(4, 1);
    for si = 1:4
        h(si) = patch(NaN, NaN, state_colors{si}, 'facealpha', 0.5, 'parent', subplot(2,2,4));
    end
    legend(h, state_labels, 'location', 'south', 'orientation', 'horizontal', 'fontsize', 10);
    
    % execute render and clear figure
    sgtitle('demographic comparison: 365-day gambling trajectories', 'fontsize', 15, 'fontweight', 'bold');
    exportgraphics(fig, 'q2_demographic_trajectories.png', 'resolution', 150);
    close(fig);
end

% render block segmenting individual variables natively
function plot_demographic_distributions(df)
    % initialize clean background canvas
    fig = figure('position', [100 100 1400 1000], 'color', 'w');
    
    % subplot 1: histogram split matching gender
    subplot(2, 2, 1);
    hold on;
    for gi = 1:2
        genders = {'male', 'female'};
        colors_g = {[0.161 0.502 0.725], [0.914 0.118 0.549]};
        labels_g = {'male', 'female'};
        g = genders{gi};
        
        % subset filtering mapping active net loss ratios
        subset = df.annual_net(strcmp(df.gender, g));
        subset_nz = subset(subset ~= 0);
        if ~isempty(subset_nz)
            histogram(subset_nz, 50, 'facecolor', colors_g{gi}, 'facealpha', 0.6, 'displayname', sprintf('%s (n=%d)', labels_g{gi}, length(subset_nz)));
        end
    end
    xline(0, '--k', 'linewidth', 1);
    xlabel('annual net ($)');
    ylabel('count');
    title('by gender (active gamblers)', 'fontweight', 'bold');
    legend('fontsize', 9);
    set(gca, 'color', 'w');
    hold off;
    
    % subplot 2: multi-line split breaking down age bracket shifts
    subplot(2, 2, 2);
    hold on;
    age_order = {'18-34', '35-49', '50-64', '65+'};
    age_colors = {[0.906 0.298 0.235], [0.902 0.494 0.133], [0.153 0.682 0.376], [0.161 0.502 0.725]};
    
    for ai = 1:4
        subset = df.annual_net(strcmp(df.age_group, age_order{ai}));
        subset_nz = subset(subset ~= 0);
        if ~isempty(subset_nz)
            histogram(subset_nz, 50, 'facecolor', age_colors{ai}, 'facealpha', 0.5, 'displayname', age_order{ai});
        end
    end
    xline(0, '--k', 'linewidth', 1);
    xlabel('annual net ($)');
    ylabel('count');
    title('by age group (active gamblers)', 'fontweight', 'bold');
    legend('fontsize', 9);
    set(gca, 'color', 'w');
    hold off;
    
    % subplot 3: education correlations mapping baseline loss patterns
    subplot(2, 2, 3);
    hold on;
    edu_list   = {'no_college', 'bachelors_plus'};
    edu_colors = {[0.906 0.298 0.235], [0.204 0.596 0.859]};
    edu_labels = {'no college', 'college+'};
    
    for ei = 1:2
        subset = df.annual_net(strcmp(df.education, edu_list{ei}));
        subset_nz = subset(subset ~= 0);
        if ~isempty(subset_nz)
            histogram(subset_nz, 50, 'facecolor', edu_colors{ei}, 'facealpha', 0.6, 'displayname', sprintf('%s (n=%d)', edu_labels{ei}, length(subset_nz)));
        end
    end
    xline(0, '--k', 'linewidth', 1);
    xlabel('annual net ($)');
    ylabel('count');
    title('by education (active gamblers)', 'fontweight', 'bold');
    legend('fontsize', 9);
    set(gca, 'color', 'w');
    hold off;
    
    % subplot 4: boxplot mapping raw counts showing problem state frequency scaling
    subplot(2, 2, 4);
    gamblers_mask = df.days_gambling > 0;
    all_prob_days = [];
    all_prob_grp  = [];
    
    for ai = 1:4
        sub_mask = strcmp(df.age_group, age_order{ai}) & gamblers_mask;
        sub_days = df.days_problem(sub_mask);
        all_prob_days = [all_prob_days; sub_days]; 
        all_prob_grp  = [all_prob_grp; ai * ones(length(sub_days), 1)]; 
    end
    
    % custom logic box renderer directly over data points
    custom_boxplot(all_prob_days, all_prob_grp, age_order);
    ylabel('days in problem state');
    xlabel('age group');
    title('problem gambling days by age', 'fontweight', 'bold');
    set(gca, 'color', 'w');
    
    %  dump command to local disk
    sgtitle('demographic distributions: annual net gambling outcomes', 'fontsize', 15, 'fontweight', 'bold');
    exportgraphics(fig, 'q2_demographic_distributions.png', 'resolution', 150);
    close(fig);
end

% internal drawing logic to handle box plot formatting 
function custom_boxplot(data, groups, xlabels)
    u_groups = unique(groups);
    hold on;
    
    % map elements linearly
    for i = 1:length(u_groups)
        g = u_groups(i);
        y = sort(data(groups == g));
        n = length(y);
        if n == 0, continue; end
        
        % compute logical quartile barriers
        q2 = median(y);
        if n > 1
            q1 = median(y(1:floor(n/2)));
            q3 = median(y(ceil(n/2)+1:end));
        else
            q1 = y; q3 = y;
        end
        
        % lock visual spread markers correctly
        iqr_val = q3 - q1;
        whisker_low = max(min(y), q1 - 1.5 * iqr_val);
        whisker_high = min(max(y), q3 + 1.5 * iqr_val);
        outliers = y(y < whisker_low | y > whisker_high);
        
        % implement rigid line rendering 
        plot([i i], [whisker_low q1], 'k-');
        plot([i i], [q3 whisker_high], 'k-');
        plot([i-0.1 i+0.1], [whisker_low whisker_low], 'k-');
        plot([i-0.1 i+0.1], [whisker_high whisker_high], 'k-');
        patch([i-0.2 i+0.2 i+0.2 i-0.2], [q1 q1 q3 q3], 'w', 'edgecolor', 'k');
        plot([i-0.2 i+0.2], [q2 q2], 'k-', 'linewidth', 2);
        
        % optionally stamp outliers independently if available
        if ~isempty(outliers)
            scatter(i * ones(size(outliers)), outliers, 10, 'k', '.');
        end
    end
    
    set(gca, 'xtick', 1:length(u_groups), 'xticklabel', xlabels);
    hold off;
end

% --- sensitivity analysis functions ---

% run secondary sensitivity matrix manually testing probability alterations 
function section_3_7_sensitivity()
    % define core fixed metrics mapping defaults
    num_people = 5000;
    days = 365;
    income = 36000;
    
    % shift casual to problem multipliers individually 
    c2p_base = 0.02;
    c2p_plus1 = 0.03;
    c2p_plus2 = 0.04;
    c2p_rates = [c2p_base, c2p_plus1, c2p_plus2];
    
    labels = {'base model (c2p = 0.02)', 'c2p rate = 0.03 (+1%)', 'c2p rate = 0.04 (+2%)'};
    results = zeros(1, 3);
    
    % execute specific run limits over isolated function iteration loop
    for i = 1:length(c2p_rates)
        results(i) = run_sim_fast(num_people, days, income, c2p_rates(i), 0.25, 0.046, 0.10, 1.0, 1.0);
    end
    
    base_net = results(1);
    pct_change = ((results - base_net) ./ abs(base_net)) * 100;
    
    % render print outputs showing changes manually
    fprintf('\n%s\n', repmat('=', 1, 60));
    fprintf('%-25s | %-15s | %-15s\n', 'parameter adjusted', 'mean annual net', 'percent change');
    fprintf('%s\n', repmat('-', 1, 60));
    
    for i = 1:length(results)
        if i == 1
            fprintf('%-25s | $%-14.2f | %-15s\n', labels{i}, results(i), 'n/a');
        else
            fprintf('%-25s | $%-14.2f | %+.1f%%\n', labels{i}, results(i), pct_change(i));
        end
    end
    fprintf('%s\n', repmat('=', 1, 60));
end

% stripped down processing loop eliminating excess visual arrays for rapid tests
function mean_net = run_sim_fast(n_people, n_days, inc, c2p, p2r, budg, h_edge, w_mult, d_mult)
    % prebuild rigid basic mapping objects mapping specific input variables
    base_rates = [0.04*d_mult, 0.15, c2p, p2r, 0.25];
    daily_rates = 1 - (1 - base_rates).^(1/365);
    
    % define constant rigid transition states avoiding struct delays
    t_mat = zeros(4,4);
    t_mat(1,:) = [1-daily_rates(1), daily_rates(1), 0, 0];
    t_mat(2,:) = [daily_rates(2), 1-daily_rates(2)-daily_rates(3), daily_rates(3), 0];
    t_mat(3,:) = [0, 0, 1-daily_rates(4), daily_rates(4)];
    t_mat(4,:) = [0, 0, daily_rates(5), 1-daily_rates(5)];
    
    % map wager configurations explicitly
    base_freq = [0, 0.142, 0.714, 0];
    mean_frac = [0, 0.016*w_mult, 0.043*w_mult, 0];
    cv = [0, 0.8, 1.0, 0];
    sigma2 = zeros(1,4);
    mu = zeros(1,4);
    
    for i = [2, 3]
        sigma2(i) = log(1 + cv(i)^2);
        mu(i) = log(mean_frac(i)) - sigma2(i) / 2;
    end
    
    net_outcomes = zeros(n_people, 1);
    monthly_inc = inc / 12;
    max_loss = -inc * budg;
    
    % loop specific logic constraints
    for p = 1:n_people
        % initial probability set based rigidly on total pop layout
        r = rand;
        if r < 0.73
            state = 1;
        elseif r < 0.95
            state = 2;
        elseif r < 0.97
            state = 3;
        else
            state = 4;
        end
        
        cum_loss = 0;
        daily_net = zeros(1, n_days);
        
        % compute single day transitions
        for d = 1:n_days
            % branch out specific bet computations eliminating function calls
            if base_freq(state) > 0 && rand < base_freq(state)
                f = lognrnd(mu(state), sqrt(sigma2(state)));
                f = min(f, 0.6);
                wager = f * monthly_inc;
                
                % apply house edge modifiers directly
                if state == 2
                    n_bets = randi([1,3]);
                    win_prob = 0.5 - h_edge/2;
                else
                    n_bets = max(1, round(lognrnd(1.39, 0.6)));
                    win_prob = 0.5 - max(h_edge, 0.15)/2;
                end
                
                per_bet = wager / n_bets;
                wins = sum(rand(1, n_bets) < win_prob);
                daily_net(d) = (wins * per_bet) - ((n_bets - wins) * per_bet);
            end
            
            % apply logic to jump immediately out of casual grouping if broke
            cum_loss = cum_loss + daily_net(d);
            
            if state == 2 && cum_loss < max_loss
                state = 1;
            else
                % transition markov state safely
                cdf = cumsum(t_mat(state, :));
                state = find(rand < cdf, 1);
            end
        end
        
        % lock sum metric
        net_outcomes(p) = sum(daily_net);
    end
    
    mean_net = mean(net_outcomes);
end
